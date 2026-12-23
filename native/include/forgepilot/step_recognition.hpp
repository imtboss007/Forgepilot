#pragma once

#include <memory>
#include <string>

#include <TDocStd_Document.hxx>

#include "analysis/AnalysisPipeline.h"
#include "analysis/Model.h"
#include "analysis/StepIndexer.h"
#include "recognition/FeatureRecognizer.h"

namespace forgepilot::native {

struct StepImportResult {
    Handle(TDocStd_Document) document;
    std::shared_ptr<oap::Model> model;
    std::shared_ptr<oap::StepIndexer> indexer;
    oap::AnalysisPipelineReport report;

    bool ok() const noexcept {
        return report.ok() && model != nullptr && indexer != nullptr;
    }
};

// Import a STEP file through OpenAutoPath's XCAF/OCCT analysis pipeline.
// The document and topology index remain alive in the returned result.
StepImportResult import_step(const std::string& step_path);

// Recognize machining features from an imported model. This function returns
// upstream recognition data without inventing dimensions or confidence scores.
oap::RecognitionResult recognize_features(const StepImportResult& imported);

const char* feature_kind_name(oap::FeatureKind kind) noexcept;

}  // namespace forgepilot::native
