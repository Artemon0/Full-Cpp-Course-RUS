#pragma once

#include "game.h"
#include "process.h"

#include <cstdint>
#include <string>

namespace cheat {

// CS:GO Legacy. Все смещения берутся из отдельного заголовка csgo_offsets.hpp:
// в legacy-ветке они стабильны и не требуют внешнего дампера.
class CsgoGame final : public Game {
public:
    const char *name() const override { return "Counter-Strike: Global Offensive (Legacy)"; }
    bool attach(std::string *error = nullptr) override;
    bool update(GameSnapshot &out) override;
    std::uint32_t pid() const override { return process_.pid(); }
    std::string offsetsInfo() const override;

private:
    Process process_;
    std::uintptr_t clientBase_ = 0;
    std::uintptr_t localPlayer_ = 0;
};

}  // namespace cheat
