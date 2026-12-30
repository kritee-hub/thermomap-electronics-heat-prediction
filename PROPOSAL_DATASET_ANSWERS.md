# Hackathon form draft: dataset section

The preliminary archive contains 120 synthetic solver-generated pairs. The repository is currently private, so a link will not be accessible to reviewers unless its visibility or reviewer access is changed.

## Dataset availability

Choose **Partially available** once the archive is attached to the application or made reachable through a share link. Until reviewers can access a verifiable sample, choose **Not currently available** rather than implying that a private link is public.

## Dataset link

Add a link only after the team has created a share link that works for evaluators. Do not use a local file path.

## Dataset details (175/200 characters)

120 synthetic solver-generated pairs: 64×64 chip-power maps (W/cell) and steady-state temperature-rise maps (K). Randomized 1–4 chip layouts; simulated, not measured PCB data.

## Data access (132/150 characters)

Local ZIP and generator ready for the team; no public link yet. Synthetic only, no personal/confidential data; licence not assigned.

## Data creation plan (172/200 characters)

Generated 120 labelled map pairs with a finite-difference steady-state solver on a 64×64 grid, varying 1–4 chip layouts, footprints and powers. Expand after quality checks.

## Model training strategy (143/150 characters)

Train a compact CNN on 96 samples; tune on 12 validation layouts; evaluate once on 12 held-out layouts. Report MAE/RMSE against solver targets.

## Planned split and independent test data (129/150 characters)

96/12/12 train/validation/test; each sample uses a distinct layout, so the 12 test layouts are held out from training and tuning.
