#include "BenchmarkWorker.h"

namespace gui {

void BenchmarkWorker::run(twosum::BenchmarkConfig config, std::atomic<bool>* cancel) {
    twosum::BenchmarkCallbacks cb;
    cb.onProgress = [this](const twosum::BenchmarkProgress& p) { emit progress(p); };
    cb.onSizeDone = [this](const twosum::SizeBenchmark& s) { emit sizeDone(s); };
    emit finished(twosum::runBenchmark(config, cb, *cancel));
}

}  // namespace gui
