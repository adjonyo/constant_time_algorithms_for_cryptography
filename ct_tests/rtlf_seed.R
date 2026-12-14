# Read by Rscript at start-up (R_PROFILE_USER) when run_statistics.sh runs RTLF: the bootstrap of the tool draws
# random samples, and a fixed seed makes its verdicts reproducible. The seed was chosen before the first run.
set.seed(20261211)
