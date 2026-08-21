# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Start here

[AGENTS.md](AGENTS.md) at the repo root is the primary AI-agent guide: build/Conan/CMake workflow, the
two-library architecture (wxdata vs. scwx-qt), manager pattern, code style, Qt `Q_EMIT` gotcha, testing,
and common tasks (e.g. adding a new radar product). Read it before making non-trivial changes — this file
only adds a directory map on top of it so you can jump straight to the right file.

## Repo map

Everything under `external/` is a vendored third-party dependency (MapLibre Native, ImGui, aws-sdk-cpp,
date, glad, stb, units, cmake-conan, etc.) — treat it as read-only unless a task specifically calls for
patching a vendored lib. The project's own code lives in three top-level trees:

### `wxdata/` — platform-independent radar data library (no Qt)
`include/scwx/...` mirrors `source/scwx/...`. Subdirectories:
- `wsr88d/` — NEXRAD file parsing. `wsr88d/rda/` = Level 2 (raw data acquisition), `wsr88d/rpg/` = Level 3
  (radar product generator, ICD products). `nexrad_file_factory.cpp` dispatches by file type.
- `awips/` — AWIPS/text product parsing (warnings, watches): `text_product_message`, `pvtec`, `ugc`, ­`wmo_header`.
- `provider/` — network data providers, one per source: `aws_level2_*`, `aws_level3_*`, `http_*`,
  `nws_api_provider`, `iem_api_provider`, `ondas_*`. `nexrad_data_provider_factory.cpp` picks the provider.
- `gr/` — GR (GRLevelX) placefile parsing (`placefile.cpp`).
- `network/` — low-level HTTP/NTP helpers (`cpr.cpp` wraps the CPR HTTP client, `ntp_client.cpp`).
- `common/`, `config/`, `types/`, `util/`, `zip/` — shared data structures, config loading (ONDAS), value
  types, generic utilities (logging, hashing, string/time helpers), zip stream read/write.

### `scwx-qt/` — Qt6 GUI application (all Qt code lives here, never in wxdata)
`source/scwx/qt/`:
- `main/` — entry point (`main.cpp`), `application.cpp`, `main_window.cpp/.hpp/.ui` (primary window),
  `theme.cpp` (light/dark theming), `program_options.cpp` (CLI args).
- `manager/` — singleton managers coordinating global state via Qt signals/slots (see AGENTS.md's Manager
  Pattern section): `radar_product_manager`, `settings_manager`, `alert_manager`, `placefile_manager`,
  `timeline_manager`, `hotkey_manager`, `provider_manager`, `download_manager`, `task_manager`, etc.
- `map/` — MapLibre-based map rendering: one `*_layer.cpp` per overlay type (`radar_product_layer`,
  `alert_layer`, `placefile_layer`, `marker_layer`, `color_table_layer`, `overlay_layer` = map chrome/HUD,
  `map_widget.cpp` = the QWidget hosting the map, `map_context.cpp`, `map_provider.cpp`.
- `view/` — bridges wxdata radar products to renderable data: `level2_product_view`,
  `level3_radial_view`, `level3_raster_view`, `overlay_product_view`, `radar_product_view_factory.cpp`.
- `gl/` — raw OpenGL plumbing: `gl_context.cpp`, `shader_program.cpp`, `gl/draw/` (per-primitive draw classes).
- `ui/` — dialogs and widgets (`*.cpp` + matching `*.ui` Qt Designer files): dock widgets
  (`control_dock_widget`, `alert_dock_widget`, `animation_dock_widget`), dialogs (`settings_dialog`,
  `about_dialog`, `county_dialog`, `custom_layer_dialog`, `edit_*_dialog`), `top_bar_widget`,
  `alert_badge_widget`.
- `settings/` — typed settings definitions (one file per settings category, backed by QSettings via
  `settings_variable`/`settings_interface`): `general_settings`, `map_settings`, `hotkey_settings`,
  `palette_settings`, `alert_palette_settings`, `product_settings`, `text_settings`, `unit_settings`, etc.
- `model/` — Qt item models for views: `alert_model`/`alert_proxy_model`, `layer_model`, `marker_model`,
  `placefile_model`, `radar_site_model`, `tree_model`/`tree_item`.
- `types/` — Qt-layer value types/enums (`hotkey_types`, `map_types`, `layer_types`, `radar_site_types`,
  `placefile_types`, `github_types` for update checks, `appearance_values`).
- `request/`, `util/`, `config/`, `external/` — async request wrappers (`download_request`,
  `nexrad_file_request`), misc utilities (`network`, `json`, `color`, `maplibre`, `palette_file`,
  `texture_atlas`, `tooltip`), `config/radar_site.cpp` + `county_database.cpp`, and small vendored bits
  (`stb_image.cpp`).

### `test/` — GTest suite, mirrors `wxdata`'s namespace tree plus `qt/`
`source/scwx/{awips,common,config,gr,network,provider,types,util,wsr88d,qt}/`, files named `*.test.cpp`.
`wxtest.cpp` is the GTest entry point. `test/data/` (a git submodule) holds sample NEXRAD/placefile
fixtures referenced via the `SCWX_TEST_DATA_DIR` macro — running tests writes into it, so `git checkout`
those paths before committing (see AGENTS.md's Cursor Cloud section).

### Other top-level directories
- `tools/` — build/setup scripts (`setup-<platform>-<generator>-<config>.sh|bat`), `scwx_config.cmake`
  (defines `scwx_python_setup()`/`scwx_output_dirs_setup()`), `tools/conan/profiles/` (per-platform Conan
  profiles), `tools/ci/`.
- `data/` — `db/` (counties database source), `nsis/` (Windows installer script assets).
- `model/` — PlantUML/Papyrus architecture diagrams (`.uml`/`.di`/`.notation`) for scwx, Qt/Mapbox, Boost,
  and std library types; not part of the build.
- `.github/workflows/ci.yml` — canonical CI build matrix (also referenced in AGENTS.md).

## Conventions not already in AGENTS.md
- One header + one `.cpp` per class, named after the class in `snake_case` (e.g. `RadarProductManager` →
  `radar_product_manager.hpp/.cpp`); Qt Designer forms are the matching `.ui` file alongside them.
- Namespace directories mirror the include path exactly on both sides (`wxdata/include/scwx/wsr88d/` ↔
  `wxdata/source/scwx/wsr88d/`, `scwx-qt/source/scwx/qt/manager/` = `namespace scwx::qt::manager`).
