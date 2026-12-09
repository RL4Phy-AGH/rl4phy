#include "ActionInitialization.hh"
#include "DetectorConstruction.hh"
#include "EventAction.hh"
#include "GeometryStream.hh"
#include "GrpcClient.hh"
#include "PrimaryGeneratorAction.hh"
#include "SteppingAction.hh"

#include "FTFP_BERT.hh"
#include "G4EmStandardPhysics_option4.hh"
#include "G4Event.hh"
#include "G4MTRunManager.hh"
#include "G4RunManagerFactory.hh"
#include "G4StepLimiterPhysics.hh"
#include "G4UImanager.hh"
#include "G4UserRunAction.hh"
#include "G4ios.hh"

#include <cstdlib>
#include <cstring>
#include <memory>
#include <utility>

namespace
{
    // Sending the data collected by original EventAction via grpc
    class RL4PhysEventAction : public EventAction
    {
    public:
        explicit RL4PhysEventAction(std::shared_ptr<grpc::Channel> channel)
            : fClient(std::move(channel)) {}

        void EndOfEventAction(const G4Event *event) override
        {
            EventAction::EndOfEventAction(event);

            fClient.SendSiPlate(
                event->GetEventID(),
                fEin, fEout,
                fP.x(), fP.y(), fP.z(),
                fEdep, fExited, fSawHadron);
        }

    private:
        GrpcClient fClient;
    };

    // As in other examples, the master thread sends the geometry before each run
    class RL4PhysRunAction : public G4UserRunAction
    {
    public:
        explicit RL4PhysRunAction(std::shared_ptr<grpc::Channel> channel)
            : fClient(std::move(channel)) {}

        void BeginOfRunAction(const G4Run *) override
        {
            if (auto sent = GeometryStream::SendForRun(fClient))
            {
                G4cout << "Geometry sent over gRPC: " << sent << " bytes" << G4endl;
            }
        }

    private:
        GrpcClient fClient;
    };

    class RL4PhysActionInitialization : public ActionInitialization
    {
    public:
        explicit RL4PhysActionInitialization(std::shared_ptr<grpc::Channel> channel)
            : fChannel(std::move(channel)) {}

        void BuildForMaster() const override
        {
            SetUserAction(new RL4PhysRunAction(fChannel));
        }

        void Build() const override
        {
            SetUserAction(new PrimaryGeneratorAction);
            auto *eventAction = new RL4PhysEventAction(fChannel);
            SetUserAction(eventAction);
            SetUserAction(new RL4PhysRunAction(fChannel));
            SetUserAction(new SteppingAction(eventAction));
        }

    private:
        std::shared_ptr<grpc::Channel> fChannel;
    };

}

int main(int argc, char **argv)
{
    if (argc < 2)
    {
        G4cerr << "Usage:" << G4endl;
        G4cerr << "  " << argv[0] << " macro.mac [--threads N] [--grpc-host HOST:PORT]"
               << G4endl;
        G4cerr << "  " << argv[0] << " --export-gdml geometry.gdml" << G4endl;
        return 1;
    }

    // ------------------------------------------------------------
    // Command line options
    // ------------------------------------------------------------

    G4String macroFile = "";
    G4String grpcHost = "localhost:50051";
    G4String gdmlFile = "";
    G4int nThreads = 1;

    for (int i = 1; i < argc; ++i)
    {
        if (std::strcmp(argv[i], "--threads") == 0)
        {
            if (i + 1 < argc)
            {
                nThreads = std::atoi(argv[++i]);
            }
            else
            {
                G4cerr << "Missing value after --threads" << G4endl;
                return 1;
            }
        }
        else if (std::strcmp(argv[i], "--grpc-host") == 0 && i + 1 < argc)
        {
            grpcHost = argv[++i];
        }
        else if (std::strcmp(argv[i], "--export-gdml") == 0 && i + 1 < argc)
        {
            gdmlFile = argv[++i];
        }
        else
        {
            macroFile = argv[i];
        }
    }

    // ------------------------------------------------------------
    // Run manager
    // ------------------------------------------------------------

    std::unique_ptr<G4RunManager> runManager(
        G4RunManagerFactory::CreateRunManager(G4RunManagerType::MT));
    if (auto *mtRunManager = dynamic_cast<G4MTRunManager *>(runManager.get()))
    {
        mtRunManager->SetNumberOfThreads(nThreads);
        G4cout << "Using multithreading with " << mtRunManager->GetNumberOfThreads()
               << " threads" << G4endl;
    }

    auto channel = grpc::CreateChannel(grpcHost, grpc::InsecureChannelCredentials());
    G4cout << "gRPC -> " << grpcHost << G4endl;

    // ------------------------------------------------------------
    // User initialization
    // ------------------------------------------------------------

    auto *physicsList = new FTFP_BERT;
    physicsList->ReplacePhysics(new G4EmStandardPhysics_option4); // EMZ
    physicsList->RegisterPhysics(new G4StepLimiterPhysics);

    runManager->SetUserInitialization(new DetectorConstruction);
    runManager->SetUserInitialization(physicsList);
    runManager->SetUserInitialization(new RL4PhysActionInitialization(channel));

    // ------------------------------------------------------------
    // Initialize kernel
    // ------------------------------------------------------------

    runManager->Initialize();

    // ------------------------------------------------------------
    // GDML export mode
    // ------------------------------------------------------------

    if (!gdmlFile.empty())
    {
        const G4bool written = GeometryStream::WriteToFile(gdmlFile);
        if (written)
        {
            G4cout << "Geometry exported to: " << gdmlFile << G4endl;
        }
        return written ? 0 : 1;
    }

    // ------------------------------------------------------------
    // Batch macro execution
    // ------------------------------------------------------------

    if (macroFile.empty())
    {
        G4cerr << "No macro file provided" << G4endl;
        return 1;
    }

    auto *uiManager = G4UImanager::GetUIpointer();
    const G4int status = uiManager->ApplyCommand("/control/execute " + macroFile);
    if (status != 0)
    {
        G4cerr << "Error executing macro: " << macroFile << G4endl;
        return 1;
    }
    return 0;
}
