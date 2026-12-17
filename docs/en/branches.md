# Branch Workflow

- **`main`**: stable, released stages only (`stage1-audited`, etc.). Never commit in-progress work directly to `main`.
- **`develop`**: integration branch accumulating completed, verified stages.
- **`develop_hiri`**: active working branch for stage development.

## Merge & Tag Policy

1. All stage work is committed in small Conventional Commits on `develop_hiri`.
2. When all stage tests pass in Debug, Release, and ASan+UBSan, `develop_hiri` is merged into `develop` with `--no-ff`.
3. `develop` is re-tested and tagged (`stage2-functions-tools`, etc.), then pushed to `origin`.
