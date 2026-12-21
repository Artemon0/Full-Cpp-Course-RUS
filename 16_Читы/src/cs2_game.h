#pragma once

#include "cs2_offsets.h"
#include "game.h"
#include "process.h"

#include <filesystem>
#include <string>

namespace cheat {

class Cs2Game final : public Game {
public:
    explicit Cs2Game(const std::filesystem::path &dumperDir = {});

    const char *name() const override { return "Counter-Strike 2"; }
    bool attach(std::string *error = nullptr) override;
    bool update(GameSnapshot &out) override;
    std::uint32_t pid() const override { return process_.pid(); }
    std::string offsetsInfo() const override;

private:
    std::uintptr_t entityFromIndex(std::uintptr_t entityList, std::uint32_t index) const;

    Process process_;
    std::filesystem::path dumperDir_;
    cs2::Cs2Offsets offsets_;
    std::uintptr_t clientBase_ = 0;
    std::uintptr_t localPawn_ = 0;
    std::uintptr_t localSceneNode_ = 0;
};

}  // namespace cheat
