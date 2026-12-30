# ThermoMap: electronics heat prediction

ThermoMap is an early project for predicting steady-state heat patterns on a simplified 2D electronics board. The intended direction is a compact CNN surrogate trained on power maps and checked against a finite-difference solver.

## Current release

This repository currently contains a reproducible **synthetic proof-of-concept dataset**, not a trained or hardware-validated model. The v0.1 archive includes 120 paired 64 × 64 maps: 96 training, 12 validation, and 12 held-out test layouts. Inputs are chip power per cell (W); targets are solver-generated temperature rise above ambient (K). Layouts vary chip count, location, footprint, and power.

These values are numerical solutions of an idealized homogeneous-board model. They are not thermal-camera data or measurements from a physical PCB. See the archive README and `parameters.json` for assumptions and limitations.

## Files

- `thermomap_preliminary_dataset_v0.1.zip` — maps, metadata, solver parameters, sample visualization, dataset README, and generator source.
- `generate_thermomap_dataset.c` — standalone dependency-free C generator.
- `PROGRESS.md` — current implementation state and next steps.
- `PROPOSAL_DATASET_ANSWERS.md` — concise draft text for the hackathon dataset section.

## Regenerate the dataset

With a C compiler installed:

```sh
cc -O3 generate_thermomap_dataset.c -lm -o generate_thermomap_dataset
./generate_thermomap_dataset regenerated_dataset
```

The generator uses a fixed seed and writes a fresh set of CSV maps, metadata, parameters, and an SVG preview to the requested directory.

## Planned development

1. Review the numerical output and add solver consistency checks.
2. Build a compact CNN baseline using the 96 training layouts.
3. Tune on the 12 validation layouts and report metrics on the 12 held-out layouts.
4. Compare predictions to the solver using MAE and RMSE; test generalization to new layouts and powers.
5. Expand the dataset and calibrate the model against physical measurements before making real-board accuracy claims.

The repository is private while the work is under development. No reuse licence has been assigned yet.
