# Overview

RL4Phy connects Geant4 simulations to Python, so that simulated particle
data can be recorded, viewed and later used to train reinforcement-learning
agents.

## How the pieces fit

1. **Geant4 application** (`geant4/`) runs the simulation. Three are
   included: MUonE (three silicon stations in a muon beam) and the Geant4
   examples B1 and B5.
2. **gRPC link** (`proto/rl4phy.proto`) carries the detector geometry at the
   start of each run, then one message per event with its trajectories and
   scoring.
3. **Python server** (`python/server.py`) receives that stream, writes
   layer crossings to Parquet and draws geometry and tracks.
4. **Rerun viewer** shows the result in the browser.

## Quick start

```sh
docker compose up --build
```

Then open
<http://localhost:9090?url=rerun%2Bhttp%3A%2F%2Flocalhost%3A9876%2Fproxy>.
You should see the MUonE stations and one muon track.

To record crossings, set `RL4PHY_DATASET_DIR=/datasets` before starting;
files appear in `datasets/`.

## Status

The Gymnasium environment in `python/rl4phy_env/` does not read current
recordings yet; it is being rebuilt.

## Content of the docks  (TBD)

* How this works
* What is the goal 
* How to run simple example, complete with training 
* How to add your own simulation case 
