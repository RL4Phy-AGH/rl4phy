#pragma once

#include <grpcpp/grpcpp.h>

#include "rl4phy.grpc.pb.h"

#include <chrono>
#include <iostream>
#include <memory>
#include <string>

// Threading: one client instance per thread; the grpc::Channel handed to the
// constructor is thread-safe and may be shared between them.
class GrpcClient {
public:
  explicit GrpcClient(std::shared_ptr<grpc::Channel> channel)
      : fStub(rl4phys::SendService::NewStub(std::move(channel))) {}

  ~GrpcClient() { CloseStream(); }

  GrpcClient(const GrpcClient&) = delete;
  GrpcClient& operator=(const GrpcClient&) = delete;

  void SendEventScoring(float edep_MeV, int event_id) {
    rl4phys::Data packet;
    auto* scoring = packet.mutable_event_scoring();
    scoring->set_edep(edep_MeV);
    scoring->set_event_id(event_id);
    Send(packet);
  }

  // No example sends these any more - the trajectories below replaced them -
  // but they stay for the same reason StepHit stays in the proto: they are the
  // only way to get per-step kinematics over the wire.
  void SendStepHit(float x, float y, float z,
                   float px, float py, float pz, float e_kin_MeV,
                   int track_id, int event_id, int parent_id, int pdg) {
    rl4phys::Data packet;
    auto* hit = packet.mutable_step_hit();
    hit->set_x(x);
    hit->set_y(y);
    hit->set_z(z);
    hit->set_px(px);
    hit->set_py(py);
    hit->set_pz(pz);
    hit->set_e_kin(e_kin_MeV);
    hit->set_track_id(track_id);
    hit->set_event_id(event_id);
    hit->set_parent_id(parent_id);
    hit->set_pdg(pdg);
    Send(packet);
  }

  void SendStepHit(const rl4phys::StepHit& hit) {
    rl4phys::Data packet;
    *packet.mutable_step_hit() = hit;
    Send(packet);
  }

  // One summary per event for the double arm spectrometer (B5). The caller
  // fills the message, since which hit collections make up an event is the
  // example's business, not the transport's.
  void SendB5Event(const rl4phys::B5Event& event) {
    rl4phys::Data packet;
    *packet.mutable_b5_event() = event;
    Send(packet);
  }

  // Every trajectory of one event, filled by TrajectoryStream.hh. One call per
  // event and not one per step: a trajectory only means anything whole, and the
  // per-step version cost thousands of round trips per event for the same
  // picture.
  // Si plate one message per event
  void SendSiPlate(int event_id, float ekin_in, float ekin_out, float px, float py,
                   float pz, float edep, bool exited, bool hadronic) {
    rl4phys::Data packet;
    auto* event = packet.mutable_si_plate();
    event->set_event_id(event_id);
    event->set_ekin_in(ekin_in);
    event->set_ekin_out(ekin_out);
    event->set_px(px);
    event->set_py(py);
    event->set_pz(pz);
    event->set_edep(edep);
    event->set_exited(exited);
    event->set_hadronic(hadronic);
    Send(packet);
  }

  void SendTrajectories(const rl4phys::EventTrajectories& trajectories) {
    rl4phys::Data packet;
    *packet.mutable_event_trajectories() = trajectories;
    Send(packet);
  }

  // Geometry hand-off (issue #18), once per run - see
  // GeometryStream::SendForRun. Unlike the per-step calls this one waits for the
  // server, because the first of them goes out before the first event of the
  // job and the Python side may still be coming up.
  //
  // Only the first one waits, though. Once a send has failed, the receiver has
  // had its thirty seconds and is not there; a run of B5/run1.mac with nothing
  // listening spent two minutes in this function rather than thirty seconds,
  // which reads like a broken build to anyone working on the Geant4 half alone.
  // What goes is the waiting, not the attempt: every later run still calls, so
  // a receiver that turns up in the meantime gets the geometry of the runs
  // after it, only now the call fails at the speed of a refused connection
  // instead of stalling the run.
  //
  // The latch is a plain member rather than a static: a client belongs to one
  // thread, and since only the master sends geometry, one client does all the
  // sending for a job. A caller that builds a fresh client per run instead gets
  // a fresh latch with it and would wait thirty seconds every run again, so a
  // run action holds its client for as long as it lives - which is what B5's
  // GrpcRunAction and MUonE's RunAction do.
  bool SendGeometry(const std::string& gdmlContent) {
    rl4phys::GeometryFile packet;
    packet.set_gdml(gdmlContent);

    rl4phys::Reply reply;
    grpc::ClientContext context;
    context.set_wait_for_ready(!fGeometryFailed);
    context.set_deadline(std::chrono::system_clock::now() +
                         std::chrono::seconds(30));
    const grpc::Status status = fStub->SendGeometry(&context, packet, &reply);
    if (!status.ok()) {
      // Not suppressed after the first the way the per-step failures are:
      // geometry is what everything else is drawn on, so a run that lost it has
      // to say so. The first line carries the reason and the second one does
      // not repeat it, which keeps three later lines from burying it.
      if (!fGeometryFailed) {
        fGeometryFailed = true;
        std::cerr << "SendGeometry failed: " << status.error_message()
                  << "; later runs will not wait for a receiver." << std::endl;
      } else {
        std::cerr << "SendGeometry failed again: this run's geometry reached "
                     "nobody." << std::endl;
      }
    }
    return status.ok();
  }

private:
  void OpenStream() {
    fWriter = fStub->SendDataStream(&fStreamCtx, &fStreamReply);
  }

  void CloseStream() {
    if (!fWriter) return;
    fWriter->WritesDone();
    // Reply was passed to SendDataStream(); Finish() takes no args in this gRPC.
    Report(fWriter->Finish());
    fWriter.reset();
  }

  // First Send opens the stream; destructor closes it.
  void Send(const rl4phys::Data& packet) {
    if (!fWriter) OpenStream();
    if (!fWriter->Write(packet) && !fWarned) {
      fWarned = true;
      std::cerr << "gRPC stream write failed."
                << std::endl;
    }
  }

  // The per-step senders are fire-and-forget, but a dead server would otherwise
  // fail silently for the whole run, so say it once.
  void Report(const grpc::Status& s) {
    if (s.ok() || fWarned) return;
    fWarned = true;
    std::cerr << "gRPC send failed (" << s.error_message()
              << "); further failures suppressed." << std::endl;
  }

  std::unique_ptr<rl4phys::SendService::Stub> fStub;
  grpc::ClientContext fStreamCtx;
  rl4phys::Reply fStreamReply;
  std::unique_ptr<grpc::ClientWriter<rl4phys::Data>> fWriter;
  bool fWarned = false;
  bool fGeometryFailed = false;
};
