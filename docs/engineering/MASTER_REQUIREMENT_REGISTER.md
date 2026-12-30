# ForgePilot master requirement register

**Framework:** Universal Master Prompt V11  
**Target:** \`imtboss007/Forgepilot\`  
**Branch:** \`main\`  
**Register revision:** Initial ForgePilot adaptation, 2026-12-27  
**Baseline:** \`f88cf1c99128d8a063351e131b1396a6bd04cea9\` (before native envelope bridge)  
**Latest commit at register creation:** \`303b9e26041e56ac495a09159021ea906d633d29\`  
**Current verification:** Python CI passed on \`390a008\`; native CI on \`390a008\` failed at CMake generation because the ForgePilot target directly referenced a Qt imported target outside its visible scope. A dependency-boundary correction is committed as \`303b9e2\`; its Actions runs are pending/in progress. See the run links in the project changelog / GitHub Actions.

This is a product-specific traceability register, not a mandate to install the entire V11 technology catalogue. ForgePilot is currently an engineering-oriented Python/C++20/OpenCASCADE command-line and library foundation. It is not yet a full desktop/mobile product. V11's UI, AI, marketing and creative catalogues are therefore assessed conditionally rather than added as arbitrary dependencies.

## Status vocabulary

- **EXISTING AND WORKING** — present in the inspected repository and supported by test evidence.
- **EXISTING BUT DEFECTIVE** — present but a verified defect exists.
- **PARTIALLY IMPLEMENTED** — useful foundation exists but acceptance criteria are incomplete.
- **MISSING** — applicable capability is not present.
- **AVAILABLE IN EXISTING DEPENDENCY** — upstream already provides relevant functionality.
- **AVAILABLE FROM EXTERNAL SOURCE** — a candidate is known but not integrated.
- **SELECTED FOR IMPLEMENTATION** — explicitly chosen, work not yet complete.
- **IMPLEMENTED** — code has been committed; test verification may still be pending.
- **TESTED AND PASSED** — relevant tests completed successfully.
- **FAILED** — a test or workflow failed.
- **BLOCKED** — cannot proceed until a named dependency/decision is resolved.
- **NOT APPLICABLE** — the requirement does not fit the present product scope; reason recorded.
- **NOT SUITABLE** — assessed and rejected for a technical/product reason.
- **NOT INVESTIGATED** — retained in the register; research has not yet been completed.

## A. Section-by-section coverage (V11 sections 1–72)

| V11 section | Requirement / scope | ForgePilot status | Evidence, decision or next action |
|---:|---|---|---|
| 1 | Ultimate mission: improve the actual repository through a complete engineering lifecycle | EXISTING AND WORKING | Work is being committed to the supplied repository. Continue inspect → implement → test → verify. |
| 2 | Universal application adaptation | EXISTING AND WORKING | Applied as a project-specific process; do not import unrelated SaaS assumptions. |
| 3 | Zero-omission control and explicit statuses | PARTIALLY IMPLEMENTED | This register starts traceability. Technique-level and source-level investigation remains outstanding as listed below. |
| 4 | Select/reuse/repair/replace/reject rather than install everything | EXISTING AND WORKING | OpenAutoPath/OCCT are retained; no new CAM kernel is being introduced for envelope construction. |
| 5 | Actual GitHub repository inspection | PARTIALLY IMPLEMENTED | Repository, main branch, SHA, tree, CI workflows, key source files and run history inspected. Issues/PRs, full dependency audit and complete code inventory not yet inspected. |
| 6 | Adaptive large-repository inspection and hang prevention | EXISTING AND WORKING | Targeted tree/file fetches and job-log tail used; no full repository dump. Maintain this practice. |
| 7 | Change protection and safe Git operations | EXISTING AND WORKING | Fast-forward updates used with expected-SHA lease. No force-push, merge or deployment. Continue checking main head before each write. |
| 8 | Virtualisation, OS and device-testing source catalogue | NOT INVESTIGATED | Product has no GUI or device package yet. Revisit for desktop/mobile application acceptance; do not treat viewport emulation as device testing. |
| 9 | AI coding agents and developer workflows | NOT APPLICABLE | No need to install coding agents into the CNC product. Specialist review roles can be used; genuine agent spawning must only be reported when a real tool executes. |
| 10 | UI libraries, component systems and design references | NOT APPLICABLE | No application shell exists. Select a coherent UI stack only when the desktop/mobile workflow is scoped. |
| 11 | AI-native interfaces and agent protocols | NOT APPLICABLE | No generative or conversational product interface is in the current implementation scope. |
| 12 | Frontend architecture, state, data and testing libraries | PARTIALLY IMPLEMENTED | Python tests and native CMake CI exist; frontend technology is not selected because no frontend exists. |
| 13 | Research, search, crawling and browser automation | NOT APPLICABLE | Not required by deterministic CAD/CAM geometry core. Could support a separate public-source research workflow later; never use to infer machining dimensions. |
| 14 | API, MCP and backend framework catalogue | NOT INVESTIGATED | No network API/MCP product boundary is implemented. Do not introduce until a user-facing service or automation requirement exists. |
| 15 | AI agent frameworks | NOT APPLICABLE | Toolpath planning must remain deterministic, traceable and reviewable; an agent framework is not a geometry or safety kernel. |
| 16 | AI memory and knowledge systems | NOT APPLICABLE | No AI knowledge assistant is in current scope. Machine/tool library provenance is structured domain data, not conversational memory. |
| 17 | Model and inference technologies | NOT APPLICABLE | No model inference is required for current envelope geometry or collision calculations. Any future AI assistance must not silently control machining decisions. |
| 18 | Document and data intelligence | PARTIALLY IMPLEMENTED | STEP/XCAF ingestion exists. PDF/DXF drawing ingestion is missing and belongs to a later CAD/drawing intake milestone. OCR is not selected. |
| 19 | Automation and workflow engines | NOT APPLICABLE | GitHub Actions is the current build/test automation. External orchestration products are unnecessary for this native core stage. |
| 20 | Analytics and business intelligence | NOT APPLICABLE | No business analytics product requirement. Engineering reports and machine-readable diagnostics remain in scope. |
| 21 | Developer tools and additional systems | NOT INVESTIGATED | Existing Python/CMake toolchain is working. Additional listed tools require task-specific compatibility and licence assessment. |
| 22 | Additional product and creative sources | NOT APPLICABLE | Primarily interface/creative/agent references; no present product shell to apply them to. |
| 23 | Source identity, licence and compatibility verification | PARTIALLY IMPLEMENTED | OpenAutoPath commit is pinned and upstream notices are documented. Full per-candidate verification is outstanding; no candidate is treated as approved without evidence. |
| 24 | UX concepts, glass navigation and usability principles | NOT APPLICABLE | No GUI yet. Preserve as future UI acceptance checklist, not current native-core work. |
| 25 | Nine usability laws | NOT APPLICABLE | Apply when a user-facing workflow exists; not meaningful for current native libraries/CLI alone. |
| 26 | Anti-AI-slop design audit | NOT APPLICABLE | No visual interface exists to audit. Apply before accepting a future app shell. |
| 27 | Visual surface techniques | NOT APPLICABLE | UI-only; deferred until interface implementation. |
| 28 | Advanced preloaders | NOT APPLICABLE | No application loading experience exists. Artificial delays are prohibited. |
| 29 | Advanced visual experience references | NOT APPLICABLE | No marketing or experiential front-end scope. |
| 30 | Motion and interaction principles | NOT APPLICABLE | No interactive UI. Revisit for accessible setup review and toolpath visualisation screens. |
| 31 | Interactive visual experiences | NOT APPLICABLE | No interactive visual lab requirement; 3D machining visualisation is a separate engineering requirement and must be accurate, not decorative. |
| 32 | Design language presets | NOT APPLICABLE | No UI design system exists. |
| 33 | Motion graphics and VFX catalogue | NOT APPLICABLE | Decorative VFX do not improve CNC geometry correctness or machine safety. |
| 34 | Background design engine | NOT APPLICABLE | No UI surfaces. |
| 35 | Card geometry and surface engine | NOT APPLICABLE | No UI surfaces. |
| 36 | Interactive shapes, icons and controls | NOT APPLICABLE | No GUI controls yet. Any future control must perform a real action. |
| 37 | Advanced colour engineering | NOT APPLICABLE | No GUI or chart palette is present. |
| 38 | Graphic composition and illustration | NOT APPLICABLE | No visual product shell. Engineering drawing output remains a future functional requirement. |
| 39 | Motion for backgrounds/cards/shapes/icons | NOT APPLICABLE | No visual interface. |
| 40 | Shaders and advanced VFX | NOT APPLICABLE | Not required for core B-rep collision or deterministic geometry. Future 3D view must first meet geometric fidelity/performance criteria. |
| 41 | Creative experience lab | NOT APPLICABLE | Not part of the CNC product's current core value; do not create a disconnected visual playground. |
| 42 | Data visualisation and technical interfaces | PARTIALLY IMPLEMENTED | JSON diagnostics exist. Toolpath/stock visualisation and setup sheets remain missing; use CAD-appropriate geometry, not decorative charts. |
| 43 | AI-native and generative interfaces | NOT APPLICABLE | No AI interface; preserve human approval for all future machining decisions. |
| 44 | Modular design/motion/VFX/3D engines | NOT APPLICABLE | Avoid premature abstractions. Current geometry code remains a small native bridge around OCCT. |
| 45 | AI automation and open-source AI applications | NOT APPLICABLE | These products are not needed for the native CAM kernel. |
| 46 | Open-source replacement and cost analysis | PARTIALLY IMPLEMENTED | Open-source-first dependency policy exists. New dependencies require licence, build, security and cost review. |
| 47 | Multi-agent orchestration systems | NOT APPLICABLE | No agent orchestration runtime is required inside ForgePilot. Do not claim external agents were launched from this session. |
| 48 | Specialist responsibilities | EXISTING AND WORKING | Used as review lenses (repository, native geometry, CI, safety); these are not represented as independently running agents. |
| 49 | Parallel execution and safe integration | PARTIALLY IMPLEMENTED | GitHub operations have been sequential and SHA-guarded. No concurrent code-writing agents/worktrees used. |
| 50 | Adaptive execution speed | EXISTING AND WORKING | Focus on current CI defect and native integration, not broad unbounded catalogue research. |
| 51 | Desktop/mobile responsive testing | NOT APPLICABLE | No desktop/mobile application exists. This remains a release requirement for a future user-facing shell. |
| 52 | Performance engineering | PARTIALLY IMPLEMENTED | Native CI build and geometry regression are present. Runtime/performance baselines for large assemblies and sweeps are missing. |
| 53 | Accessibility | NOT APPLICABLE | No GUI yet. Must be applied to any future desktop/mobile workflow and visualisation. |
| 54 | Security | PARTIALLY IMPLEMENTED | CI has read-only permissions and native geometry inputs validate dimensions/provenance. Threat modelling, parser hardening and dependency scans remain. |
| 55 | Automated testing | PARTIALLY IMPLEMENTED | Python test suite and native regression targets are configured. Native envelope test suite awaits successful Actions execution. |
| 56 | GitHub Actions | PARTIALLY IMPLEMENTED | CI runs are inspected. Native failure at CMake configure was diagnosed and corrected; rerun is pending. |
| 57 | Seven implementation workstreams | PARTIALLY IMPLEMENTED | For ForgePilot the relevant workstreams are repository intelligence, CAD/CAM engineering, data visualisation, responsive UI (later), QA, security and CI. Creative UI lab is not a current stream. |
| 58 | Documentation suite | PARTIALLY IMPLEMENTED | Existing README, safety, roadmap and upstream register retained. This document adds requirement traceability; further reports should be evidence-driven, not empty templates. |
| 59 | Requirement traceability | IMPLEMENTED | This file records section-level applicability and status. Exact source/technique catalogue remains in the supplemental register below. |
| 60 | SaaS launch/discovery directories | NOT APPLICABLE | No launch, marketing or SaaS directory-submission objective was supplied for ForgePilot. |
| 61 | GitHub Spec Kit | NOT INVESTIGATED | The staged specify/plan/tasks/implement/validate pattern is applied manually. Installing Spec Kit is not a current dependency. |
| 62 | AXIVESTRA/AXIMACH continuity | NOT APPLICABLE | Separate projects and repositories; do not mix their modules or requirements into ForgePilot. |
| 63 | P0–P3 priority levels | IMPLEMENTED | Immediate CMake CI failure takes precedence over new features; native geometry verification precedes Stage C. |
| 64 | Twenty-phase controlled execution sequence | PARTIALLY IMPLEMENTED | Repository baseline, implementation, test, CI and correction used. Remaining phases are staged against the native CAM roadmap. |
| 65 | Final acceptance conditions | PARTIALLY IMPLEMENTED | Per-commit evidence is recorded. Complete product acceptance is premature while desktop UI, swept collision, stock simulation and controller-specific NC are absent. |
| 66 | Project identity, branch and commit report | IMPLEMENTED | Actual branch/SHAs and CI run IDs are verified from GitHub. |
| 67 | Requirement coverage report | PARTIALLY IMPLEMENTED | Section-level coverage is included here; technique-level investigation and source decisions remain open. |
| 68 | Source intelligence report | PARTIALLY IMPLEMENTED | Pinned upstreams are documented. The V11 candidate list is inventoried below, with unverified items explicitly marked. |
| 69 | Actual capability counts | PARTIALLY IMPLEMENTED | Known capabilities are enumerated in the current baseline below; a complete deduplicated count awaits a broader audit. |
| 70 | Implementation report | IMPLEMENTED | Commits and the native envelope bridge are recorded in Git history and documentation. |
| 71 | Testing report | PARTIALLY IMPLEMENTED | Python CI passed; native CI rerun is pending after a verified CMake-scope correction. |
| 72 | Delivery report and proof of completion | PARTIALLY IMPLEMENTED | No production/release claim. Outstanding work and verification gaps remain explicit. |

## B. Current ForgePilot capability baseline (not a complete product audit)

| Capability | Current assessment | Evidence / limitation |
|---|---|---|
| Typed machine, axis, tool, stock, feature and workholding domain | EXISTING AND WORKING | Python domain models and tests. |
| Explicit tool assembly envelope inputs | EXISTING AND WORKING | Cutter/shank/holder/spindle roles; measured radii and axial positions; geometry source/revision; gauge-plane convention. |
| Python-to-native versioned JSON payload | IMPLEMENTED | \`ToolAssemblyEnvelope.to_native_payload()\`; Python regression test added. |
| Native OCCT envelope solids | IMPLEMENTED; VERIFICATION PENDING | One separate cylindrical B-rep per declared segment, B-rep validity and volume checks; CLI and native tests added. Accuracy is explicitly an envelope approximation. |
| STEP/XCAF import and feature recognition | EXISTING AND WORKING | Pinned OpenAutoPath bridge; two native STEP fixtures in CI. |
| Hole and pocket path previews | EXISTING AND WORKING | Neutral preview only, not executable NC; existing fixture metrics documented in README/roadmap. |
| Static stock/fixture and fixture/fixture B-rep checks | EXISTING AND WORKING | Common-volume, touch, minimum-distance and clearance checks. |
| WCS rigid transforms | EXISTING AND WORKING | Explicit 3x4 transform; rejects scale, shear and reflection. |
| Static holder/spindle-vs-workholding clearance | MISSING | Stage C. Preserve per-component identity and source provenance. |
| Toolpath motion schema/pose interpretation | MISSING | Must inspect actual hole/pocket JSON before coding. |
| Swept holder/spindle collision | MISSING | Stage D; conservative sweep first; no exact-certificate claim. |
| Cutter engagement semantics | PARTIALLY IMPLEMENTED | Must explicitly distinguish permitted cutting engagement from non-cutting collision. |
| Machine kinematics/enclosure/tool-change clearance | MISSING | Later digital-twin stage. |
| Stock removal, gouge and remaining-stock verification | MISSING | Evaluate mature upstream simulation rather than reimplementing a kernel. |
| Controller-specific postprocessors | MISSING | NC generation remains disabled. |
| Desktop and Android applications | MISSING | Not to be represented as available. |
| PDF/DXF drawing intake | MISSING | Future document/CAD intake stage. |
| Production safety certification | MISSING | Qualified engineering review and prove-out remain mandatory. |

## C. V11 technology/source catalogue — explicit disposition

The following candidates are retained from V11. Except for the pinned and already documented dependencies named in the first table, candidates marked **NOT INVESTIGATED** have not been source-, version-, maintenance- or licence-verified in this adaptation. A name in this register is not an endorsement, dependency or selected implementation.

### C1. Virtualisation, OS and device testing — section 8

| Candidate(s) | Status | ForgePilot disposition |
|---|---|---|
| Veyra; EmberbirdOS; Vectras VM; QubeVM; VirtualBox; QEMU; Android Emulator Container Scripts; Waydroid; Bliss OS; Android-x86 | NOT INVESTIGATED | No app/device test target exists yet. Later evaluate QEMU/VirtualBox for host-independent testing only if needed; Android emulator for an Android shell. |

### C2. Coding agents and developer workflow — section 9

| Candidate(s) | Status | ForgePilot disposition |
|---|---|---|
| Unslop; gstack; Ruflo; OpenHands; OpenCode; Goose; Aider; Cline; Roo Code; Continue; mini-SWE-agent; SWE-agent; Vercel Agent Skills; Impeccable; Taste Skill; UI UX Pro Max; UI Skills; Emil Kowalski Skills; Anthropic Skills; Hallmark; VoltAgent/awesome-design-md; MCO; AI Orchestrator; Claude Squad; Vibe Kanban | NOT INVESTIGATED | No coding-agent dependency selected. Treat as optional operator/developer tools, not runtime product capabilities. |

### C3. UI/component/design sources — section 10

| Candidate(s) | Status | ForgePilot disposition |
|---|---|---|
| Unlumen UI; Magic UI; SmoothUI; Generative UI; Skiper UI; Animmaster Lib; ThreeUI; React Bits; Cult UI; Origin UI; Aceternity UI; Motion Primitives; shadcn/ui; Radix UI; Mantine; DaisyUI; Animate UI; CopilotKit; Spell UI; Craftwork; 8bitcn; Planes; Park UI; Canvas UI; SpaceXSI; Mobbin; Awesome Design.md | NOT INVESTIGATED | No frontend stack exists. UI references must be reconsidered only after user workflows and platform targets are defined; verify commercial asset rights. |

### C4. AI interfaces, frontend, research and backend — sections 11–14

| Candidate(s) | Status | ForgePilot disposition |
|---|---|---|
| A2UI; Vercel AI SDK; AG-UI; LangGraph; SwarmVault; AnythingLLM; Khoj; AFFiNE; AppFlowy; OpenUI | NOT INVESTIGATED | No AI UI selected; not required for deterministic native geometry. |
| React Flow/xyflow; React Three Fiber; Drei; GSAP; React Hook Form; Zod; React Grid Layout; TanStack Table; TanStack Virtual; Apache ECharts; Supabase; Dexie.js; PowerSync; Temporal; Playwright; Vitest; Renovate; Spectral; Backstage; Turborepo; Nx; Rushstack | NOT INVESTIGATED | Several are potential future UI/testing candidates; no frontend architecture decision is made yet. |
| GPT Researcher; Perplexica; SearXNG; Crawl4AI; Firecrawl; STORM; Scrapling; ScrapeGraphAI; Browser Use; Crawlee; Scrapy; Apify; OpenSERP; AnyCrawl; Agent Reach | NOT INVESTIGATED | Research/crawling is not part of the geometry kernel; do not use scraped content as engineering dimensions or safety evidence. |
| MCP Python SDK; MCP TypeScript SDK; FastAPI; Prefect; Marvin | NOT INVESTIGATED | Defer until a defined API/MCP service boundary is required. |

### C5. Agent frameworks, memory, inference and document intelligence — sections 15–18

| Candidate(s) | Status | ForgePilot disposition |
|---|---|---|
| Agno; Pydantic AI; Flowise; Langflow; AutoGPT; CrewAI; Microsoft Agent Framework; CAMEL-AI; MetaGPT | NOT INVESTIGATED | Not required by the current native CAD/CAM implementation. |
| Graphiti; Mem0; Cognee; LightRAG; RAGFlow | NOT INVESTIGATED | No conversational memory/RAG capability selected. Engineering source provenance remains explicit domain data. |
| llama.cpp; vLLM; Ollama; Hugging Face Transformers; Unsloth; SGLang | NOT INVESTIGATED | No inference runtime selected. If AI-assisted feature interpretation is introduced, keep it advisory and independently validated. |
| Docling; MinerU; PaddleOCR; MarkItDown; Tesseract | NOT INVESTIGATED | Potential PDF/drawing/document intake candidates; defer to the drawing-ingestion milestone and test engineering drawing fidelity before selection. |

### C6. Automation, analytics and developer/business sources — sections 19–21

| Candidate(s) | Status | ForgePilot disposition |
|---|---|---|
| n8n; Activepieces; Trigger.dev | NOT INVESTIGATED | Current workflow automation is GitHub Actions; do not add an automation server to the native app without a concrete workflow. |
| DuckDB; ClickHouse; Apache Superset; Metabase; OpenBB; OpenSanctions; Indian Banking Dashboard; BankPulse – BFSI Analytics; OpenComps; World Company Database | NOT APPLICABLE | Business/finance intelligence is unrelated to ForgePilot's current CNC programming workflow. |
| Ruff; uv; Bun; Zed; Infisical; OpenGTM; OpenProspector; OpenEnrich; OpenOutreach; Open Hunter; Company Contact Scraper; Radial Lead Scraper; BlitzProspector; Scout; GeoLeadScraper; DataForge; KeeLead; Leadgen; OpenBower; Bricks; Apollo; Reacher; OpenAVMKit; Pelias; Photon; Overpass API; OSMnx; Open Prompt Gallery; Langfuse; Promptfoo; prompts.chat; YouMind; PromptHero; Medi Gen AI; VoiceStudio; HyperFrames; Hallmark | NOT INVESTIGATED / NOT APPLICABLE BY SUBCATEGORY | Lead generation, marketing, location, prompt gallery and media tools are not CNC capabilities. Ruff is already part of the Python quality workflow; verify exact pinned/declarative state during dependency audit. |

### C7. Additional creative/product references — section 22

| Candidate(s) | Status | ForgePilot disposition |
|---|---|---|
| Orca; Strata; Magnitude; SpaceXSI; Mobbin; Emil Kowalski Skills | NOT INVESTIGATED | No current selection. Revisit only if their exact identity and a concrete engineering/UI use case are verified. |

### C8. Existing upstream CAD/CAM register — section 23 and native engineering scope

| Candidate | Status | Evidence / decision |
|---|---|---|
| OpenAutoPath | VERIFIED; EXISTING AND WORKING | Immutable commit \`778ef2b19cf268fffcd8121e57930c05a3b28331\`; native bridge uses upstream core. Preserve MIT licence and third-party notices. |
| OpenCASCADE | AVAILABLE IN EXISTING DEPENDENCY | Existing OCCT B-rep STEP and solid-check kernel; package build configured through conda-forge. Verify exact transitive licence set before distribution. |
| Clipper2 | AVAILABLE IN EXISTING DEPENDENCY | Upstream build fetches a pinned commit; verify upstream third-party notices before redistributing. |
| OpenCAMLib | AVAILABLE IN EXISTING DEPENDENCY | Pinned through OpenAutoPath's build; use only via an upstream-supported API and preserve its licence terms. |
| FreeCAD / Path workbench | AVAILABLE FROM EXTERNAL SOURCE; NOT INVESTIGATED IN THIS V11 ADAPTATION | Existing upstream register records it as an interoperability/algorithm candidate. No new integration is selected. |
| PyCAM | NOT INVESTIGATED | Existing upstream register records historical/reference status; no production dependency selected. |

## D. UI and creative technique catalogue — sections 24–41

**Present applicability:** NOT APPLICABLE to the current native CLI/library surface because there is no user-facing UI to redesign. The techniques are retained here as future design acceptance inputs. They must not displace geometry correctness, collision validation or operator safety work.

### D1. UX concepts — section 24
- [ ] Dark-pattern detection/prevention.
- [ ] Ink trap.
- [ ] Layout shift.
- [ ] Badge.
- [ ] Command palette.
- [ ] Hanging punctuation.
- [ ] Bottom sheet.
- [ ] Swipe to delete.
- [ ] Optimistic update.
- [ ] Above-the-fold composition.
- [ ] Truncation.
- [ ] Floating action button.
- [ ] Pull to refresh.
- [ ] Segmented control.
- [ ] Breadcrumbs.
- [ ] Hamburger navigation.
- [ ] Infinite scroll.
- [ ] Combobox.
- [ ] Frosted Glass Menu.
- [ ] Bending Tab Bar.
- [ ] Stretchy Highlight.
- [ ] Law of Closure.
- [ ] Zeigarnik Effect.
- [ ] Useful Empty States.
- [ ] Banner Blindness.
- [ ] Visual Hierarchy.
- [ ] Sticky Action Bar.
- [ ] One Primary Button.
- [ ] Total Price Upfront.
- [ ] Live Preview.
- [ ] Forgiving Search.
- [ ] Icons Need Labels.
- [ ] Inline Validation.
- [ ] Address Autocomplete.
- [ ] Smart Defaults.
- [ ] Recently Viewed.

### D2. Nine usability laws — section 25
- [ ] Jakob's Law.
- [ ] Hick's Law.
- [ ] Fitts's Law.
- [ ] Von Restorff Effect.
- [ ] Doherty Threshold.
- [ ] Miller's Law.
- [ ] Goal-Gradient Effect.
- [ ] Aesthetic-Usability Effect.
- [ ] Peak-End Rule.

### D3. Anti-AI-slop signs — section 26
- [ ] Arrows on every button.
- [ ] Unnecessary dots between words.
- [ ] Overused eyebrow labels.
- [ ] Generic cream backgrounds everywhere.
- [ ] Repetitive italic headline emphasis.
- [ ] Excessive sparkle icons.
- [ ] Everything inside cards.
- [ ] Gratuitous "quiet".
- [ ] Unnecessary numbered sections.
- [ ] Pulsing green dots.
- [ ] Generic blurry hero glows.
- [ ] Repetitive default typography.
- [ ] Coloured left borders everywhere.
- [ ] Repeated three-icon card sections.
- [ ] Pills above every headline.
- [ ] Gratuitous "real".
- [ ] Fabricated statistics.
- [ ] Repetitive two-word sentences.
- [ ] Every section fading in on scroll.
- [ ] Unnecessary dithering.

### D4. Visual techniques — section 27
- [ ] Alpha borders.
- [ ] Consistent icon strokes.
- [ ] OKLCH gradients.
- [ ] Correct object-fit.
- [ ] Multiply blend mode.
- [ ] Underlines.
- [ ] Dynamic viewport height.
- [ ] Drop shadows.
- [ ] Avatar rings.
- [ ] Accent colour systems.

### D5. Preloader concepts — section 28
- [ ] Portfolio Zoom.
- [ ] Sliced Letters.
- [ ] Curtain Lift.
- [ ] Gradient Sweep.
- [ ] Spinning Cube.
- [ ] Blurred Clip.
- [ ] Hero Drop.
- Policy: use only during actual loading; no artificial wait or fake progress; respect reduced motion.

### D6. Advanced visual references — section 29
- [ ] Action Spiral.
- [ ] Dynamic Hand.
- [ ] Infinite Gallery.
- [ ] Zero Gravity.
- [ ] 3D Environment.
- [ ] Dust Hologram.

### D7. Motion principles — section 30
- [ ] Rolling Numbers.
- [ ] Staggering.
- [ ] Exaggeration.
- [ ] Shared Element Transitions.
- [ ] Origin Awareness.
- [ ] Morph.
- [ ] Scroll Snap.
- [ ] Squash and Stretch.
- [ ] Rubber Banding.
- [ ] Labor Illusion.
- [ ] Doherty Threshold.
- [ ] Anticipation.
- [ ] Skeleton Screens.
- [ ] Fitts's Law.
- [ ] Von Restorff Effect.
- [ ] Change Blindness.
- [ ] Interruptible Motion.
- [ ] Peak-End Rule.
- [ ] Fling.

### D8. Interactive visual experiences — section 31
- [ ] Particle Scatter.
- [ ] Blueprint Reveal.
- [ ] Gravity Page.
- [ ] Exploded View.
- [ ] Jelly Scroll.
- [ ] Page Road.
- [ ] Flavor Spin.
- [ ] Photo Tunnel.
- [ ] Spiral Gallery.
- [ ] Letter Portal.
- Note: an engineering exploded assembly view may become functionally relevant; visual effects are not a substitute for dimensionally correct CAD.

### D9. Design language presets — section 32
- [ ] Minimalist premium.
- [ ] Swiss/editorial.
- [ ] Modern enterprise SaaS.
- [ ] Glassmorphism.
- [ ] Neumorphism.
- [ ] Bento-grid.
- [ ] Brutalist.
- [ ] Neo-brutalism.
- [ ] Cyberpunk.
- [ ] Futuristic sci-fi.
- [ ] Cinematic dark.
- [ ] Luxury metallic.
- [ ] Holographic.
- [ ] Organic/liquid.
- [ ] Retro-futurism.
- [ ] Y2K-inspired.
- [ ] Terminal/developer.
- [ ] Data-dense professional.
- [ ] Scientific/technical.
- [ ] Spatial/3D.
- [ ] Generative art.
- [ ] Editorial storytelling.
- [ ] High-contrast accessibility.
- [ ] Industrial engineering.
- [ ] Mobile-first consumer.

### D10. Motion graphics and VFX — section 33
- [ ] Cinematic: depth of field, motion blur, lens flare, bloom, film grain, chromatic aberration, vignette, light leaks, volumetric light, atmospheric fog, god rays, glow, reflection, refraction, distortion, heat haze and liquid glass.
- [ ] Particles/generative: particle systems, morphing, trails, explosions, attraction, repulsion, flow fields, noise fields, procedural patterns, generative geometry, organic morphing, cellular automata, fractals, reaction-diffusion, fluid, smoke-like, fire-like and weather effects, energy fields.
- [ ] Transitions: zoom-through, liquid, shape morphing, masking, circular/radial reveal, directional/curved wipes, glitch, pixelation, distortion, morphing typography, 3D page, flip and scroll-driven transitions.
- [ ] Motion typography: kinetic, scramble, typewriter, split text, character/word/line reveal, line drawing, text masking/morphing, 3D, displacement, variable-font animation, counters and split-flap.
- [ ] 3D: interactive cards, product viewers, rotation, exploded views, camera orbit/dolly, spatial navigation, interactive environments, WebGL, WebGPU, Three.js, React Three Fiber and Drei.
- [ ] Audio-reactive: waveforms, frequency spectrum, beat detection, audio-reactive particles/geometry, real-time visualisers, Web Audio API and optional WebXR.

### D11. Backgrounds — section 34
- [ ] Colour: solid, gradients, linear, radial, conic, mesh, aurora, layered, OKLCH, animated and context-aware backgrounds.
- [ ] Geometric: grids, dots, lines, diagonals, hexagons, isometric grids, polygons, tessellations, mathematical/procedural, SVG and Canvas patterns.
- [ ] Organic: noise, fractal noise, flow fields, waves, liquid forms, mesh deformation, cellular patterns, particles, fog, haze, lighting and textures.
- [ ] Dimensional: layered depth, multi-plane parallax, perspective grids, 3D structures, reflective surfaces, shader backgrounds and interactive environments.
- [ ] Animated: colour/pattern movement, morphing geometry, particles, waves, pointer/scroll and optional audio response.
- Acceptance: readability, theme consistency, performance and reduced-motion support.

### D12. Card/surface geometry — section 35
- [ ] Basic: sharp/rounded rectangles, variable-radius corners, asymmetric corners, superellipses, squircles, pills, circles, ovals, chamfered, cut, notched, angled and curved shapes.
- [ ] Advanced: hexagons, octagons, diamonds, trapezoids, parallelograms, irregular polygons, organic blobs, SVG paths, clip-path, masks and parametric geometry.
- [ ] Construction: layered, split, overlapping, floating, stacked, offset, framed, borderless, outlined, cutout, nested, expandable, morphing, perspective, fold-inspired, segmented and depth-layered cards.
- [ ] Surfaces: matte, frosted, translucent, glass, metallic, brushed metal, textured, soft, directional/ambient shadows, inner shadows, edge lighting, alpha/gradient borders, animated borders and reflective edges.
- Policy: do not turn every interface element into a card.

### D13. Interactive controls — section 36
- [ ] Click/hover/press-responsive icons.
- [ ] Morphing, stateful, expand/collapse and context-sensitive icons.
- [ ] Animated toggles.
- [ ] Drag-responsive and gesture-responsive controls.
- [ ] Clickable/ selectable/resizable circles, polygons and shapes.
- [ ] Shape-based navigation and progress.
- [ ] Interactive graph nodes and timeline markers.
- [ ] Chart legends and visual filters.
- [ ] Workspace tiles and context menus.
- [ ] Expandable panels.
- Acceptance: mouse, keyboard and touch support; meaningful action; default, hover, focus, active, selected, disabled, loading and error states where applicable.

### D14. Colour engineering — section 37
- [ ] Primary, secondary, accent, tertiary, neutral and semantic/status palettes.
- [ ] Surface, background, border, focus and data-visualisation colours.
- [ ] HEX, RGB, HSL, HSV, OKLCH and OKLAB.
- [ ] Perceptual interpolation and alpha transparency.
- [ ] Multiply, Screen, Overlay, Soft Light, Difference and Hue blend modes.
- [ ] Gradient meshes, dynamic gradients and colour morphing.
- [ ] Duotone, temperature, adaptive accents and ambient colour.
- [ ] Holographic, metallic and spectral gradients.
- [ ] Light-responsive and depth-responsive colour.
- Acceptance: contrast and never colour alone for status.

### D15. Graphic composition — section 38
- [ ] Asymmetric and balanced asymmetry.
- [ ] Editorial composition.
- [ ] Dynamic grids.
- [ ] Layered and overlapping layouts.
- [ ] Diagonal and radial composition.
- [ ] Modular layouts.
- [ ] Grid-breaking composition.
- [ ] Split-screen.
- [ ] Full-bleed.
- [ ] Spatial and perspective layouts.
- [ ] Negative space.
- [ ] Duotone.
- [ ] Halftone.
- [ ] Grain and noise textures.
- [ ] Line art.
- [ ] Isometric illustrations.
- [ ] Geometric/abstract graphics.
- [ ] SVG and procedural/generative illustrations.
- [ ] Blueprint, wireframe and topographic graphics.
- [ ] Art-directed cropping, image masking/reveal/transitions.
- [ ] Variable/fluid, outlined, masked, layered and kinetic typography.
- Acceptance: text readability is more important than decoration.

### D16. Motion targets — section 39
- [ ] Background gradient movement, morphing, parallax, procedural motion, particles, flow fields, texture, waves, lighting and pointer/scroll response.
- [ ] Card lift, tilt, perspective, elasticity, magnetic movement, depth, expansion, morphing, shared transition, flip, reveal, stacks and drag/reorder.
- [ ] Shape morphing, path interpolation, organic deformation, squash/stretch, rotation, expansion and SVG mask animation.
- [ ] Icon stroke drawing, path morphing, rotation, scale, direction, toggle, loading, success and error states.
- [ ] Pointer tracking, springs, rubber-band, drag, fling, gestures, scroll, anticipation and interruptible motion.

### D17. Shader/VFX engineering — section 40
- [ ] Specular highlights.
- [ ] Fresnel.
- [ ] Reflection/refraction.
- [ ] Environment mapping.
- [ ] Bloom.
- [ ] Ambient occlusion.
- [ ] Soft shadows.
- [ ] Volumetric lighting.
- [ ] Rim and edge lighting.
- [ ] Surface distortion.
- [ ] Dynamic reflection.
- [ ] Metallic/holographic shading.
- [ ] Fog/haze.
- [ ] Glow/light rays.
- [ ] Film grain and lens effects.
- [ ] Heat distortion.
- [ ] Fragment/vertex shaders.
- [ ] Procedural/noise/distortion/liquid/glass/metallic shaders.
- [ ] Dissolve/displacement.
- [ ] Pixelation/halftone.
- [ ] Wave deformation.
- [ ] Colour grading.
- [ ] Pointer/scroll/data-responsive VFX.
- Acceptance: GPU budget, fallbacks and device capability.

### D18. Creative lab — section 41
- [ ] Design presets.
- [ ] Components.
- [ ] Navigation/glass navigation.
- [ ] Micro-interactions.
- [ ] Transitions.
- [ ] Cinematic effects.
- [ ] Particles.
- [ ] Shaders.
- [ ] 3D.
- [ ] Typography.
- [ ] Generative visuals.
- [ ] Data visualisation.
- [ ] AI interfaces.
- [ ] Responsive previews.
- [ ] Accessibility.
- [ ] Performance.
- Decision: do not create a standalone lab unless a concrete product need emerges.

## E. Data/AI/product architecture — sections 42–46

| Requirement | Status | ForgePilot acceptance decision |
|---|---|---|
| Bar, line, area, pie/donut, scatter, heat map, treemap, Sankey and network charts | NOT APPLICABLE currently | Use only where machining or operations data provides measurable value. |
| Workflow/dependency graphs, process maps, node editors, timelines and Gantt | PARTIALLY IMPLEMENTED | Process maps/operation sequencing may be useful later; no UI exists. |
| Maps and geographic visualisations | NOT APPLICABLE | No geographic product requirement. |
| 3D visualisation and large virtualised tables | MISSING / FUTURE | Accurate toolpath/stock/fixture 3D view and engineering tables may be required in later desktop application. |
| Zoom/pan, filtering and PDF/SVG export | MISSING / FUTURE | Add with actual viewer/reporting workflow. |
| A4/A3/A2/A1/A0 technical output | MISSING / FUTURE | Relevant to drawing/setup-sheet output; validate scale, margins, title blocks and line weights. |
| Streaming, structured output, agent activity, approval and recovery | NOT APPLICABLE currently | If AI is later introduced, retain explicit tool actions and human approval. |
| Design token/theme/component/motion/VFX/particle/shader/3D/visualisation engine | NOT APPLICABLE currently | Avoid premature front-end architecture. |
| Responsive/accessibility/performance/device capability management | MISSING / FUTURE | Required before a GUI release. |
| n8n, Open WebUI, Langfuse, AutoGPT, Dify | NOT INVESTIGATED | Optional self-hosted systems; not native dependencies and not selected. |
| Open-source replacement/cost engine | PARTIALLY IMPLEMENTED | Open-source-first is a rule; every future dependency requires separate code/model/hosting/compute cost and licence review. |

## F. Agent, QA and delivery controls — sections 47–56

| Requirement | Status | Evidence / next action |
|---|---|---|
| Choose agent tooling only when suitable | NOT APPLICABLE | Do not install agent runtimes into CNC application. |
| Specialist responsibility model | EXISTING AND WORKING | Repository/native geometry/QA/licence roles used as review lenses; no claim of independent agent execution. |
| Independent parallel agent tasks | NOT INVESTIGATED | Current connected GitHub operation is not a multi-agent code execution environment. Use isolated worktrees/branches only when supported. |
| Task IDs, scopes, owned files and acceptance criteria | PARTIALLY IMPLEMENTED | Record per engineering batch and commit. |
| Desktop/tablet/mobile/device validation | NOT APPLICABLE currently | Future GUI acceptance. |
| Native performance baselines | MISSING | Add benchmark fixture for multi-segment assembly construction, B-rep comparison and eventually motion sweeps. |
| Accessibility | NOT APPLICABLE currently | Future GUI acceptance; reduced motion, keyboard and contrast mandatory. |
| Security | PARTIALLY IMPLEMENTED | Fail-closed parsing and geometry validation; add fuzzing, malformed STEP/JSON regression, dependency and supply-chain checks. |
| Python unit/lint CI | TESTED AND PASSED on \`390a008\` | GitHub Actions run 52121567454. |
| Native OCCT CI | FAILED on \`390a008\`; correction committed | Run 52121567412 failed at CMake generation before native compile. Corrective commit \`303b9e2\` changes Qt linkage to existing \`OAP::ToolLibrary\`. |
| Native rerun after fix | BLOCKED/PENDING VERIFICATION | Run 52122368903. No build or test pass may be claimed until completed. |
| Browser/visual regression | NOT APPLICABLE | No web or desktop application exists. |
| Security/licence scans | MISSING | Add suitable automated checks after toolchain/dependency inventory. |

## G. Requirement and release priority — sections 57–65

| Priority | ForgePilot scope |
|---|---|
| P0 | Native CMake/CI failures; malformed geometry/input acceptance; unsafe false-negative collision behaviour; data-loss or provenance defects. |
| P1 | Native tool component geometry, static holder/spindle clearance, motion format/pose interpretation, swept non-cutter clearance, stock verification. |
| P2 | Machine envelope/kinematics, robust CAD intake, setup sheets, performance, usability and traceability. |
| P3 | Optional desktop visual polish, motion, VFX and creative presentation after functional UI requirements are fixed. |

The ForgePilot implementation sequence remains:

1. Verify Python and native CI for the envelope bridge.
2. Correct native build/test failures before Stage C.
3. Stage C: static holder/spindle component clearance against stock, fixtures and clamps; no intentional cutter engagement collision flag.
4. Stage D: inspect actual neutral hole/pocket preview JSON, define pose/reference semantics, then implement conservative non-cutting swept-volume checks.
5. Stage E: machine geometry and three-axis kinematics.
6. Stage F: stock removal, gouge and remaining-stock validation using mature upstream tools where suitable.
7. Stage G: controller-specific postprocessors with dialect fixtures and operator approval.
8. Only then plan the desktop/mobile user workflow and its UI technology stack.

Do not skip a stage based on the existence of a data model or a successful unrelated test.

## H. Evidence and change log

| Date | Commit / run | Change | Evidence/status |
|---|---|---|---|
| 2026-12-27 | \`f88cf1c99128d8a063351e131b1396a6bd04cea9\` | Explicit Python tool assembly envelope model | Python CI run 52113718312: success. |
| 2026-12-27 | \`390a00875b90fa0632a1fda072d278faa54c1254\` | Python native payload; OCCT cylinder-envelope geometry; CLI; tests; docs | Python CI run 52121567454: success. Native CI run 52121567412: failed before compilation at CMake target visibility. |
| 2026-12-27 | \`303b9e26041e56ac495a09159021ea906d633d29\` | Fix native executable dependency to use \`OAP::ToolLibrary\` rather than directly naming out-of-scope \`Qt6::Core\` | Native run 52122368903: in progress at last check. Python run 52122368841: queued/in progress at last check. |
| Pending | Stage B acceptance | Successful configure, all native targets compile, native geometry tests pass, CLI JSON contract passes | Do not mark complete until GitHub Actions confirms. |
| Pending | Stage C | Holder/spindle static clearance against workholding | Not started. |

## I. Rules for updating this register

1. Preserve original section IDs and source names.
2. Change status only when backed by inspection, a concrete implementation or test result.
3. Add links to exact commits, workflow runs and relevant files.
4. Keep NOT INVESTIGATED items visible; do not silently delete them.
5. Do not turn a candidate into a selected dependency without identity, licence, compatibility and cost checks.
6. Do not label a section completed because its report was written.
7. Reassess applicability when the project gains a desktop/mobile interface, external API, AI feature or commercial-launch scope.
8. Keep the native CAM engineering sequence and safety gates authoritative over decorative/marketing enhancements.


## J. Additional deliverable-name traceability — section 58

V11 lists suggested report names, not mandatory empty-file generation. ForgePilot will reuse equivalent evidence and create a standalone file only when it contains meaningful maintained information.

| Suggested document | Status | Current equivalent / decision |
|---|---|---|
| MASTER_SOURCE_REGISTER.md | PARTIALLY IMPLEMENTED | \`integrations/UPSTREAMS.md\`; extend it rather than duplicate it. |
| REPOSITORY_VERIFICATION_REPORT.md | MISSING | Useful after full repository/PR/issues audit; not yet created. |
| LICENSE_AND_COMMERCIAL_USE_MATRIX.md | PARTIALLY IMPLEMENTED | Licence notes in \`integrations/UPSTREAMS.md\`; full matrix awaits dependency audit. |
| TECHNOLOGY_COMPATIBILITY_MATRIX.md | NOT INVESTIGATED | Create only when new candidates are investigated and compared. |
| EXISTING_TECHNIQUE_INVENTORY.md | PARTIALLY IMPLEMENTED | \`native/README.md\`, roadmap and this capability baseline. |
| TARGET_APPLICATION_CAPABILITY_AUDIT.md | PARTIALLY IMPLEMENTED | This register's capability baseline; expand after UI/application workflows exist. |
| DESIGN_SYSTEM_ARCHITECTURE.md | NOT APPLICABLE | No UI shell exists. |
| MOTION_ENGINE_SPECIFICATION.md | NOT APPLICABLE | No motion engine required for current native core. |
| VFX_ENGINE_SPECIFICATION.md | NOT APPLICABLE | No VFX engine required. |
| THREE_D_AND_SHADER_CAPABILITY_REPORT.md | NOT APPLICABLE currently | Future engineering viewer should use accurate CAD geometry; defer shaders/effects. |
| AI_INTERFACE_CAPABILITY_REPORT.md | NOT APPLICABLE | No AI interface selected. |
| RESPONSIVE_DEVICE_MATRIX.md | NOT APPLICABLE currently | Create when desktop/mobile app implementation begins. |
| VIRTUALIZATION_COMPATIBILITY_MATRIX.md | NOT INVESTIGATED | No virtualised device test project yet. |
| PERFORMANCE_AUDIT.md | MISSING | Add measured native geometry/assembly and later sweep benchmarks before scalability claims. |
| ACCESSIBILITY_AUDIT.md | NOT APPLICABLE currently | Required for future UI; no interface to audit now. |
| AUTOMATED_TEST_RESULTS.md | PARTIALLY IMPLEMENTED | GitHub Actions runs and their exact evidence are tracked here; standalone report not required yet. |
| VISUAL_REGRESSION_REPORT.md | NOT APPLICABLE | No rendered user interface exists. |
| IMPLEMENTATION_CHANGELOG.md | PARTIALLY IMPLEMENTED | Git commit history and register evidence table are authoritative; avoid maintaining a duplicate manual history. |
| DESIGN_LAWS_VALIDATION_REPORT.md | NOT APPLICABLE | No GUI. |
| ANTI_AI_SLOP_DESIGN_AUDIT.md | NOT APPLICABLE | No GUI. |
| COMPONENT_CAPABILITY_REGISTRY.md | MISSING | Reconsider when native components and visual UI components grow enough to need a distinct catalogue. |
| FINAL_REGRESSION_REPORT.md | MISSING | Required before a release candidate, not at the current experimental stage. |
| RELEASE_READINESS_REPORT.md | MISSING | Required before a release candidate; current product is not release-ready. |
| GITHUB_ACTIONS_VALIDATION_REPORT.md | PARTIALLY IMPLEMENTED | Exact run IDs, SHAs, outcomes and failed-step analysis are recorded here. |
| MASTER_REQUIREMENT_REGISTER.md | IMPLEMENTED | This file. |

## K. Conditional launch-directory inventory — section 60

**Status:** NOT APPLICABLE to the current engineering sprint because no SaaS launch, marketplace listing or marketing campaign was requested. Every directory below remains unverified for current URL, eligibility, pricing, submission rules and backlink policy. This list must not be interpreted as research completed or a recommendation to submit.

Chrome Store; Crunchbase; AppSource; Trustpilot; Shopify Apps; Indie Niche; GitHub; SourceForge; Product Hunt; Hacker News; Capterra; G2; Dev.to; Wellfound; SoftwareAdvice; GetApp; DZone; HackerNoon; TrustRadius; F6S; Starter Story; YourStory; Hashnode; Indie Hackers; AlternativeTo; Alternative.me; StackShare; PrivacyTools; SaaSHub; BetaList; Failory; Toolify AI; TAAFT; Startup Fame; PeerSpot; Latka; StartupBase; TinyLaunch; Fazier; TrustMRR; Startup Stash; Indie Page; Future Tools; Uneed; FounderReports; WIP; FounderPass; Tiny Startups; LaunchingNext; MicroFounder; OSS Gallery; BoringCashCow.

When commercial launch becomes an explicit workstream, investigate each separately and classify as free, paid, editorial, community, marketplace, review or directory. Do not buy listings, manufacture reviews or create spam backlinks.

## L. Full workstream names — section 57

| Workstream | ForgePilot status |
|---|---|
| Product and dashboard design | NOT APPLICABLE until a user-facing app shell is scoped. |
| Application-wide UI/UX and design system | NOT APPLICABLE until an app shell exists. |
| Repository and capability intelligence | EXISTING AND WORKING as this register and targeted repository audits evolve. |
| Motion, VFX, 3D and creative engineering | NOT APPLICABLE as decoration; accurate engineering 3D visualisation is a later product requirement. |
| Responsive, accessibility and performance | PARTIALLY IMPLEMENTED for native build/runtime; UI portions are deferred. |
| Interactive creative experience lab | NOT SUITABLE as a standalone product feature without a genuine CNC workflow use case. |
| Data visualisation and AI-native interfaces | PARTIALLY IMPLEMENTED for machine-readable JSON reports; UI charts/AI interface are not selected. |

## M. Explicit execution-phase mapping — section 64

| V11 phase | ForgePilot execution |
|---:|---|
| 1. Repository identification and safe baseline | Done for current change batches; refresh main SHA before every write. |
| 2. Full requirement indexing | Started in this register; NOT INVESTIGATED candidate sources remain explicit. |
| 3. Architecture and functionality audit | Partial; targeted native/Python audit completed, complete repository audit remains. |
| 4. Source and technology verification | Partial; OpenAutoPath pin and current native dependencies known; V11 candidates mostly not investigated. |
| 5. Capability discovery and deduplication | Partial; current CAM/geometry capabilities mapped; complete app/product audit remains. |
| 6. Defect and gap discovery | Ongoing; CI failures found and corrected by evidence. |
| 7. Design and technical decisions | Done for the current envelope-geometry slice; Stage C decision follows Stage B verification. |
| 8. Implementation architecture | Done for versioned Python-to-native envelope bridge. |
| 9. UI/UX and design system | Deferred; there is no GUI yet. |
| 10. Core feature and workflow implementation | Ongoing; native geometry and collision roadmap. |
| 11. Motion/interaction/visual engineering | Deferred; not a native-core dependency. |
| 12. Data and AI interfaces | JSON reporting exists; AI interface not selected. |
| 13. Responsive implementation | Deferred until GUI exists. |
| 14. Performance/security/accessibility | Partial; geometry validation and build controls exist; benchmark/security audit outstanding. |
| 15. Automated tests | Python and native tests exist; verify each run. |
| 16. Actual browser/visual inspection | Not applicable until front-end exists. |
| 17. GitHub Actions | Ongoing; inspect exact runs and logs. |
| 18. Independent completeness/regression review | Ongoing per engineering stage. |
| 19. Regression correction | Applied to the observed CMake and workflow assertion defects. |
| 20. Evidence-based delivery | Ongoing; no production readiness claim. |

## N. Delivery report field checklist — sections 66–72

A future release report must include the fields below; this is a checklist, not a statement that every field is currently populated.

- **Project:** repository URL, branch, starting commit, final commit, PR if any, implementation status.
- **Requirement coverage:** sections assessed, requirements identified, applicable, existing/working, defective, incomplete, missing, implemented, tested, passed, failed, blocked and not applicable.
- **Source intelligence:** sources supplied, investigated, verified, open-source, commercial, references, selected, rejected, licence and dependency changes.
- **Capability counts:** real deduplicated counts of existing, defective, incomplete, available-unintegrated, selected, implemented, tested, passed and failed capabilities.
- **Implementation:** major improvements, pages (when present), components, architecture, backend, API, visuals, motion/VFX, AI, responsive work and file changes.
- **Testing:** commands, tests executed/passed/failed, builds, browser, visual regression, accessibility, performance, security and GitHub Actions.
- **Delivery:** commit(s), PR(s), artifacts, checksums, remaining defects, real blockers and outstanding requirements.

Do not publish capability counts until the repository inventory has actually been completed and deduplicated.


### O. Stage C implementation checkpoint — 2026-12-27

| Item | Status | Evidence |
|---|---|---|
| Native static-clearance API for declared non-cutting tool envelopes | IMPLEMENTED | `native/src/tool_assembly_clearance.cpp`; checks holder/shank/spindle-role geometry against supplied static obstacle solids. |
| Common machine-frame transform and minimum-clearance comparison | IMPLEMENTED | Reuses the rigid-transform and exact static B-rep comparison functions. |
| Cutter engagement exclusion | IMPLEMENTED | Cutter components are skipped deliberately; the report counts skipped cutters. |
| Geometry tests | CORRECTIVE TEST UPDATE REQUIRED | Initial workflow log showed 2/3 passing; the shortfall fixture intersected the holder instead of sitting 0.5 mm clear. Correct the fixture and assert the measured 0.5 mm distance. |
| CI failure propagation | CORRECTIVE WORKFLOW UPDATE REQUIRED | The custom `micromamba-shell` did not fail-fast by default; add `set -euo pipefail` to each multi-command run block so failed tests fail the job. |
| STEP/JSON command-line scene adapter | MISSING | Required before users can run the static check directly from a complete tool/stock/fixture scene. |
| Swept clearance along neutral toolpaths | NOT STARTED | Requires a reviewed pose/transform contract and conservative swept-volume implementation. |
| Machine-axis kinematics and collision certification | NOT IMPLEMENTED | Remains outside Stage C. |

Do not mark Stage C complete until the corrected native and Python workflows pass on the same commit and the API/CLI integration boundary is explicitly documented. The API implementation is present, but Stage C remains a partial engineering slice rather than an end-user finished feature.


### P. Swept-clearance engineering checkpoint — 2026-12-27

| Item | Status | Evidence / boundary |
|---|---|---|
| Conservative linear swept envelope API | IMPLEMENTED, CI PENDING | `native/src/tool_assembly_sweep_clearance.cpp`; each translated cylindrical component is enclosed by a larger cylinder per straight segment. |
| Machine-frame tool gauge-plane pose contract | IMPLEMENTED | Explicit fixed-orientation rotation and machine-coordinate gauge-plane waypoints; invalid coordinate frames and non-orthonormal rotations are rejected. |
| Cutter exclusion | IMPLEMENTED | Swept checks cover only non-cutting tool assembly components. |
| Unit tests | ADDED, CI PENDING | Intermediate-only collision, axial motion, clear remote fixture, single-pose check, coordinate-frame rejection and orientation validation. |
| Swept STEP scene CLI | TESTED AND PASSED | Native CI run 52136159273 compiled the CLI and passed the swept STEP smoke test. |
| Conservative status semantics | IMPLEMENTED | Larger-than-actual swept envelopes may produce false positives; reports say lower-bound distance and do not claim exact CAD or safety certification. |
| Hole-preview-to-gauge-plane pose conversion | TESTED AND PASSED | Native CI run 52136159273 generated and swept pose bundles for tool identities matched to measured envelope fixtures. STEP-to-machine transform remains operator-supplied. Slot/pocket conversion remains unsupported. |
| Variable orientation, rotary axes and kinematics | NOT IMPLEMENTED | Requires explicit per-pose attitude and machine-axis model. |
| Stock removal / gouge / remaining stock | NOT STARTED | Separate subsequent stage. |

Stage D is an engineering building block, not a complete collision workflow until actual generated CAM operations can be mapped into the explicit gauge-plane pose contract with independently tested datum and setup transformations. CI must pass on the final commit before this slice is marked validated.


### Q. Hole-preview-to-gauge-pose integration — 2026-12-27

| Item | Status | Evidence / boundary |
|---|---|---|
| Explicit hole-preview coordinate frame | IMPLEMENTED, CI PENDING | Hole operations and root preview identify STEP model-world coordinates; no implicit machine transform is applied. |
| Per-operation inward axis metadata | IMPLEMENTED, CI PENDING | Normalized axis is derived from operation entry to bottom and retained in the neutral preview. |
| Tool identity on measured envelope | IMPLEMENTED | Optional paired tool_number/tool_id fields; the pose adapter requires both and matches them to the operation. |
| STEP-world to machine rigid-transform validation | IMPLEMENTED | Exporter requires a finite, right-handed orthonormal 3x4 transform. |
| Cutter-end to gauge-plane conversion | IMPLEMENTED, CI PENDING | Uses measured cutter segment minimum Z relative to the gauge plane; operation diameter is checked against the declared cutter envelope. |
| Discontinuous path rejection | IMPLEMENTED | No artificial motion segments are invented between disconnected move records. |
| Multi-operation sweep report | IMPLEMENTED, CI PENDING | Native sweep CLI accepts a paths[] bundle and evaluates each matched operation separately. |
| Actual hole-preview end-to-end integration | CI PENDING | Native CI converts generated hole previews for matching tool identities and sweeps the bundle against a STEP obstacle. |
| Slot/pocket pose conversion | NOT IMPLEMENTED | Needs a separate verified path-reference and operation-axis mapping. |
| Rotary/tilting axes and machine kinematics | NOT IMPLEMENTED | Fixed-orientation engine only. |

The path-point contract follows the pinned OpenAutoPath hole implementation: the hole frame origin is the resolved entry point, the axis points entry-to-bottom, and strategy move points are built from this frame. The exporter retains the STEP-world datum and applies only the separately supplied machine transform. Do not infer or silently substitute WCS transforms.


### R. Fixed-spindle 3-axis kinematics preflight — 2026-12-27

| Item | Status | Evidence / boundary |
|---|---|---|
| Explicit tool gauge-plane reachable envelope | IMPLEMENTED | Operator supplies a machine-frame AABB for the gauge-plane reference point; it is not inferred from slide travel. |
| Fixed spindle direction and orientation tolerance | IMPLEMENTED | Machine +Z/outward direction is declared as a unit vector and compared to the local tool +Z axis of each path. |
| Gauge-plane travel validation | IMPLEMENTED | Every waypoint is checked against the reachable AABB; the convex box contains straight segments whose endpoints are inside. |
| 3-axis-only model selection | IMPLEMENTED | 4/5-axis profiles report unsupported instead of being interpreted as a 3-axis pass. |
| Unit tests and CLI | ADDED, CI PENDING | Python CI and native integration workflow must pass before this slice is considered validated. |
| Acceleration, velocity, jerk and servo dynamics | NOT IMPLEMENTED | Requires measured machine dynamic limits and a distinct motion model. |
| Machine-head/table/spindle-body collision | NOT IMPLEMENTED | Requires exact machine CAD and component motion. |
| Rotary/tilting axes | NOT IMPLEMENTED | Separate future kinematic chain models required. |



## E. Additive image-reference requirements (Images 1–9)

These nine collections are **additive** to V11 sections 1–72. They do not replace, narrow or supersede any original requirement. Each item must be assessed against the actual product and implemented only when applicable and technically justified.

| Image | Added requirement collection | ForgePilot applicability and disposition |
|---:|---|---|
| 1 | 20 signs of AI-slop design: repeated button arrows, word separators, overused eyebrows, generic cream surfaces, italic headline gimmicks, sparkle icons, card-everything layouts, gratuitous "quiet", numbered sections, pulsing green dots, blurry glows, Instrument Serif, coloured left borders, repeated three-icon cards, headline pills, gratuitous "real", fabricated statistics, two-word fragments, scroll-fade-everything and dithering. | Future UI quality gate. No current GUI to audit; preserve as an explicit design review checklist. |
| 2 | UI/UX motion craft: stagger list rows, 250 ms dropdowns, shorter exits, popover scale starting at 0.95, squash/stretch, anticipation, follow-through, arcs, ease-in-out movement and no bounce on everyday UI. | Future UI interaction gate. Validate motion purpose, reduced-motion behaviour and usability; do not force timing onto machine-critical controls. |
| 3 | Performance: compression, batched saves, fixing the measured slowest step, optimistic/instant feedback and page reuse/caching. | Applicable to future app, import and data workflows. Measure first; preserve data integrity and never present uncommitted machine changes as saved. |
| 4 | Apple-style interaction details: pill split, dock wave, head shake, step back, card tuck, glass lens, jiggle, wheel picker, ripple and dust. | Optional future visual references only. Do not add decorative motion to the engineering workspace without a real usability benefit. |
| 5 | AI/LLM concepts: tokens, top-k, BIX sampling, top-p, RAG, MCP, agents, embeddings, context window, system prompt, temperature, fine-tuning, hallucination, inference, LoRA, quantization, skills, transformers and "Lasagne". | Assess individually if AI-assisted features are proposed. "BIX sampling" and "Lasagne" require identity/meaning verification; do not invent definitions or implementation requirements. |
| 6 | High-craft transitions: dark-mode wipe, number odometer, text decode, drag lift, avatar fan-out, toast stack, swipe actions, checkmark draw, carousel depth and delete collapse. | Future UI quality gate; use only where interaction meaning and accessibility support them. |
| 7 | 20 website AI-slop indicators: repeated arrows, cream backgrounds, italic headline word, sparkles, glowing blob, tiny top labels, beta pill, three repeated icon cards, coloured left line, blinking green dot, 01/02/03 labels, word dots, fade-everything, nested cards, fancy serif, typewriter letters, squeezed letters, made-up numbers, two-word fragments and "seamless". | Future UI quality gate; preserve the explicit anti-pattern checklist. |
| 8 | Premium website craft references: morphing menu, glowing edge, minimal bento grid, revealing footer and stacking panels. | Future interface inspiration only; not a current CAM engineering requirement. |
| 9 | Tools: Three.js, GSAP, Spline, Rive, Motion, React Three Fiber, Lenis, Lottie, WebGL, shaders, OGL, Theatre.js, React Bits, Aceternity UI, Magic UI, shadcn/ui, PixiJS, p5.js, Babylon.js and Anime.js. | Not approved as a bundle. Select only after the desktop/mobile rendering architecture and engineering viewport requirements are defined; verify current maintenance, compatibility and licence for each selected tool. |

### E1. Multi-agent execution reality check

- V11 requires genuine independent agents to be reported only when an actual agent runtime executes.
- The connected tools available in this session provide GitHub repository, commit and Actions operations; they do not expose an OpenHands/OpenCode/Goose/Aider/Cline/Roo Code/mini-SWE-agent runtime or independent repository worktrees.
- Therefore, no external coding agents are claimed as launched in this session. Specialist review responsibilities may be applied as analysis lenses, but are not represented as independent agents.
- Candidate free/open-source coding agents remain unverified for this repository's current environment. Their software licence does not guarantee free model inference, compute or hosting.
- The current safe execution path is controlled GitHub changes with SHA-guarded writes and GitHub Actions verification. Reassess true parallel agents when an executable runtime and model backend are actually available.

