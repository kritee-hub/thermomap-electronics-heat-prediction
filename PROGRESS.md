# ThermoMap progress

Updated: 2026-12-30

## Completed

- Implemented a deterministic 2D steady-state finite-difference solver in C.
- Generated 120 paired 64 × 64 power and temperature-rise maps.
- Split the data into 96 training, 12 validation, and 12 independent test layouts.
- Recorded chip locations, footprints, total powers, solver iteration counts, and temperature summaries.
- Packaged the generator, model parameters, documentation, and sample SVG visualization with the dataset.
- Checked CSV dimensions, paired sample IDs, nonnegative finite values, split counts, archive integrity, and rasterized chip-power totals.

## Not completed yet

- No CNN has been trained or evaluated.
- No physical PCB or sensor measurements have been collected.
- The simplified solver has not been calibrated against a real board.
- The dataset has not been expanded beyond this initial 120-sample release.
- The repository is private; no public dataset URL or reuse licence has been chosen.

## Next steps

1. Review model assumptions and run additional solver consistency and sensitivity checks.
2. Train a small CNN on the training split and tune it only on validation data.
3. Evaluate once on held-out layouts and report MAE/RMSE against solver targets.
4. Expand toward 1,500 samples if the initial data and model checks are sound.
5. Collect or obtain physical reference measurements before claiming hardware accuracy.
