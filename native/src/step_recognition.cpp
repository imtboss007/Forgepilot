#include "forgepilot/step_recognition.hpp"

#include <stdexcept>
#include <utility>

namespace forgepilot::native {

StepImportResult import_step(const std::string& step_path)
{
    if (step_path.empty()) {
        throw std::invalid_argument("STEP file path must not be empty");
    }

    StepImportResult result;
    result.model = std::make_shared<oap::Model>();
    result.indexer = std::make_shared<oap::StepIndexer>();
    result.report = oap::AnalysisPipeline().execute(
        step_path,
        result.document,
        *result.indexer,
        *result.model,
        nullptr
    );
    return result;
}

oap::RecognitionResult recognize_features(const StepImportResult& imported)
{
    if (!imported.ok()) {
        throw std::invalid_argument(
            "Feature recognition requires a successfully imported STEP model"
        );
    }
    return oap::FeatureRecognizer().recognize(*imported.model, *imported.indexer);
}

const char* feature_kind_name(oap::FeatureKind kind) noexcept
{
    switch (kind) {
        case oap::FeatureKind::ThroughHole:
            return "through_hole";
        case oap::FeatureKind::BlindHole:
            return "blind_hole";
        case oap::FeatureKind::CountersinkHole:
            return "countersink_hole";
        case oap::FeatureKind::Slot:
            return "slot";
        case oap::FeatureKind::Pocket:
            return "pocket";
    }
    return "unknown";
}

}  // namespace forgepilot::native
