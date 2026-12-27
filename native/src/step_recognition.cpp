#include "forgepilot/step_recognition.hpp"

#include "recognition/ThreeAxisWireTraceUseCase.h"

#include <stdexcept>
#include <unordered_set>
#include <utility>

namespace forgepilot::native {

StepImportResult import_step(const std::string& step_path)
{
    if (step_path.empty()) {
        throw std::invalid_argument("STEP file path must not be empty");
    }

    StepImportResult result;
    result.model = std::make_shared<oap::Model>();
    result.model_index = std::make_shared<oap::ModelIndex>();
    result.indexer = std::make_shared<oap::StepIndexer>();
    result.report = oap::AnalysisPipeline().execute(
        step_path,
        result.document,
        *result.indexer,
        *result.model,
        nullptr
    );
    if (result.report.ok()) {
        result.model_index->build(*result.model);
    }
    return result;
}

StepFeatureRecognition recognize_features(const StepImportResult& imported)
{
    if (!imported.ok()) {
        throw std::invalid_argument(
            "Feature recognition requires a successfully imported STEP model"
        );
    }

    StepFeatureRecognition output;
    output.hole_recognition = oap::FeatureRecognizer().recognize(
        *imported.model, *imported.indexer
    );

    oap::ThreeAxisWireTraceRequest request;
    request.model = imported.model.get();
    request.modelIndex = imported.model_index.get();
    request.stepIndexer = imported.indexer.get();

    for (const auto& [face_id, kind] : output.hole_recognition.faceKind) {
        if (kind == oap::FeatureKind::ThroughHole ||
            kind == oap::FeatureKind::BlindHole ||
            kind == oap::FeatureKind::CountersinkHole) {
            request.recognizedHoleFaceIds.insert(face_id);
        }
    }

    // This use-case header is compiled into the pinned OAP::Recognition target.
    // It is an upstream internal header, not yet part of the installed SDK API.
    const oap::ThreeAxisWireTraceUseCaseResult traced =
        oap::ThreeAxisWireTraceUseCase().execute(request);
    output.three_axis_ok = traced.ok();
    output.three_axis_error = traced.error;

    if (!traced.ok()) {
        return output;
    }

    output.three_axis_features.reserve(traced.featureSubsets.size());
    for (const auto& source : traced.featureSubsets) {
        TracedFeature feature;
        feature.kind =
            source.featureKind == oap::AxisWireTraceFeatureKind::BlindSlot
                ? "blind_slot"
                : "blind_pocket";
        feature.axis_label = source.axisLabel;
        feature.root_face_id = source.rootFaceId;
        feature.root_wire_id = source.rootWireId;
        feature.face_ids = source.faceIds;
        feature.terminal_face_ids = source.terminalFaceIds;
        output.three_axis_features.push_back(std::move(feature));
    }

    output.pocket_sources.reserve(traced.pocketSources.size());
    for (const auto& source : traced.pocketSources) {
        TracedPocketSource pocket;
        pocket.kind = source.kind == oap::FeatureKind::Slot ? "slot" : "pocket";
        pocket.source_face_ids = source.sourceFaceIds;
        pocket.root_face_id = source.rootFaceId;
        pocket.root_wire_id = source.rootWireId;
        pocket.allow_open_section_contours = source.allowOpenSectionContours;
        pocket.open_boundary_face_count = source.openBoundaryFaceCount;
        output.pocket_sources.push_back(std::move(pocket));
    }

    output.outer_profiles.reserve(traced.profileSources.size());
    for (const auto& source : traced.profileSources) {
        TracedProfile profile;
        profile.unit_id = source.unitId;
        profile.axis_label = source.axisLabel;
        profile.root_face_id = source.rootFaceId;
        profile.root_wire_id = source.rootWireId;
        profile.source_face_ids = source.sourceFaceIds;
        profile.machining_face_ids = source.machiningFaceIds;
        profile.terminal_face_ids = source.terminalFaceIds;
        output.outer_profiles.push_back(std::move(profile));
    }

    return output;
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
