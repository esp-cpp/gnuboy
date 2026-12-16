// Game Boy / Color (gnuboy) as an emulator-SDK core: the port's own glue
// (../port/gameboy.cpp, on emu-sdk's compat layer) behind emu::sdk::Core.
// Built twice (sdk/CMakeLists.txt): gb.core and gbc.core, GBC_CORE_NAME.
#include <cstdio>
#include <string>

#include "emu/sdk.hpp"
#include "gameboy.hpp"

namespace sdk = emu::sdk;

namespace {

constexpr uint16_t kWidth = 160, kHeight = 144;

class GbcCore final : public sdk::Core {
public:
  sdk::Status start(const sdk::LaunchInfo &game) noexcept override {
    if (!game.rom_data || !game.rom_size) {
      return sdk::Status::Unsupported; // (the port reads the ROM from memory)
    }
    init_gameboy(game.rom_path, const_cast<uint8_t *>(game.rom_data), game.rom_size);
    started_ = true;
    return sdk::Status::Ok;
  }

  void run() noexcept override { run_gameboy_rom(); }

  void reset() noexcept override { reset_gameboy(); }

  bool save_state(const char *path) noexcept override {
    if (!path || !*path) {
      return false;
    }
    save_gameboy(path);
    return true;
  }

  bool load_state(const char *path) noexcept override {
    // (the port loads whatever the path opens: only an existing file)
    FILE *f = path && *path ? fopen(path, "rb") : nullptr;
    if (!f) {
      return false;
    }
    fclose(f);
    load_gameboy(path);
    return true;
  }

  sdk::Frame frame() noexcept override {
    const auto buffer = get_gameboy_video_buffer();
    if (buffer.empty()) {
      return {};
    }
    return {reinterpret_cast<const uint16_t *>(buffer.data()), kWidth, kHeight, kWidth};
  }

  void paused(bool) noexcept override {}

  void stop() noexcept override {
    if (started_) {
      deinit_gameboy();
      started_ = false;
    }
  }

private:
  bool started_ = false;
};

GbcCore s_core;

const sdk::CoreInfo s_info = {
    .size = sizeof(sdk::CoreInfo),
    .sdk_version = sdk::kVersion,
    .name = GBC_CORE_NAME,
    .version = GBC_CORE_VERSION,
    // (as the firmwares named them: _gb.sav, _gbc.sav)
    .save_extension = "_" GBC_CORE_NAME ".sav",
    .display_width = kWidth,
    .display_height = kHeight,
    .core = &s_core,
    .settings = nullptr,
    .setting_count = 0,
};

} // namespace

EMU_SDK_CORE(s_info)
