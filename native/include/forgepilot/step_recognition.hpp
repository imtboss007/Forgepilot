#pragma once

#include <memory>
#include <string>
#include <vector>

#include <TDocStd_Document.hxx>

#include "analysis/AnalysisPipeline.h"
#include "analysis/Model.h"
#include "analysis/ModelIndex.h"
#include "analysis/StepIndexer.h"
#include "recognition/FeatureRecognizer.h"

namespace forgepilot::native {

struct StepImportResult {
    Handle(TDocStd_Document) document;
    std::shared_ptr<oap::Model> model;
    std::shared_ptr<oap::ModelIndex> model_index;
    std::shared_ptr<oap::StepIndexer> indexer;
    oap::AnalysisPipelineReport report;

    bool ok() const noexcept {
        return report.ok() && model != nullptr &&
               model_index != nullptr && indexer != nullptr;
    }
};

struct TracedFeature {
    std::string kind;
    std::string axis_label;
    std::string root_face_id;
    std::string root_wire_id;
    std::vector<std::string> face_ids;
    std::vector<std::string> terminal_face_ids;
};

struct TracedPocketSource {
    std::string kind;
    std::vector<std::string> source_face_ids;
    std::string root_face_id;
    std::string root_wire_id;
    bool allow_open_section_contours = false;
    int open_boundary_face_count = 0;
};

struct TracedProfile {
    std::string unit_id;
    std::string axis_label;
    std::string root_face_id;
    std::string root_wire_id;
    std::vector<std::string> source_face_ids;
    std::vector<std::string> machining_face_ids;
    std::vector<std::string> terminal_face_ids;
};

struct StepFeatureRecognition {
    oap::RecognitionResult hole_recognition;
    std::vector<TracedFeature> three_axis_features;
    std::vector<TracedPocketSource> pocket_sources;
    std::vector<TracedProfile> outer_profiles;
    bool three_axis_ok = false;
    std::string three_axis_error;
};

// Import a STEP file through OpenAutoPath's XCAF/OCCT analysis pipeline.
// The document, model and topology indexes remain alive in the returned result.
StepImportResult import_step(const std::string& step_path);

// Recognize holes and their dimensions, then scan Z/Y/X three-axis features.
// Slot/pocket topology is returned as face groups; dimensional CAM validation
// remains a separate stage.
StepFeatureRecognition recognize_features(const StepImportResult& imported);

const char* feature_kind_name(oap::FeatureKind kind) noexcept;

}  // namespace forgepilot::native
