/*
 * Input Forgiveness - a Geode mod for Geometry Dash
 *
 * Fixes clicks that would otherwise be lost by a few milliseconds:
 *
 *   1. EARLY clicks (input buffer)
 *      You tap while still falling, but release before touching the ground,
 *      so the game drops the click. The mod remembers it for `margin-ms` of
 *      physics time and re-applies it the moment you land.
 *
 *   2. LATE clicks (grace window / "coyote time")
 *      You tap just after walking off the edge of a block. The mod treats
 *      you as still grounded for `margin-ms` of physics time so the jump
 *      still happens.
 *
 * Both only affect ground-based modes (cube, ball, robot, spider).
 * Ship, UFO, wave and swing already work in mid-air and are untouched.
 */

#include <cmath>
#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;

namespace {
    struct Config {
        bool enabled = true;
        bool earlyBuffer = true;
        bool lateGrace = true;
        bool player2 = true;
        bool practiceOnly = false;
        float marginSec = 0.025f;

        static Config load() {
            auto* mod = Mod::get();
            Config c;
            c.enabled = mod->getSettingValue<bool>("enabled");
            c.earlyBuffer = mod->getSettingValue<bool>("early-click-buffer");
            c.lateGrace = mod->getSettingValue<bool>("late-click-grace");
            c.player2 = mod->getSettingValue<bool>("player-2");
            c.practiceOnly = mod->getSettingValue<bool>("practice-only");
            c.marginSec = static_cast<float>(mod->getSettingValue<int64_t>("margin-ms")) / 1000.f;
            return c;
        }
    };

    struct PlayerState {
        float airTime = 0.f;
        bool graceArmed = false;
        bool bufferActive = false;
        float bufferLeft = 0.f;
        bool releasedEarly = false;
        bool releasePending = false;
        int releaseDelay = 0;
    };

    PlayerState g_state[2];
    bool g_injecting = false;

    void resetStates() {
        g_state[0] = PlayerState{};
        g_state[1] = PlayerState{};
    }

    bool isGroundMode(PlayerObject* p) {
        return !(p->m_isShip || p->m_isBird || p->m_isDart || p->m_isSwing);
    }

    bool isFalling(PlayerObject* p) {
        return p->m_isUpsideDown ? p->m_yVelocity > 0.0 : p->m_yVelocity < 0.0;
    }

    bool isActive(Config const& c, PlayLayer* pl, bool isPlayer1) {
        if (!c.enabled || c.marginSec <= 0.f) return false;
        if (!isPlayer1 && !c.player2) return false;
        if (c.practiceOnly && !pl->m_isPracticeMode) return false;
        return true;
    }

    void fireJump(GJBaseGameLayer* layer, bool down, bool isPlayer1) {
        g_injecting = true;
        layer->handleButton(down, 1, isPlayer1);
        g_injecting = false;
    }
}

class $modify(IFBaseGameLayer, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        auto* pl = PlayLayer::get();
        if (g_injecting || button != 1 || !pl || static_cast<GJBaseGameLayer*>(pl) != this) {
            GJBaseGameLayer::handleButton(down, button, isPlayer1);
            return;
        }

        auto const cfg = Config::load();
        PlayerObject* player = isPlayer1 ? m_player1 : m_player2;
        if (!player || player->m_isDead || !isActive(cfg, pl, isPlayer1)) {
            GJBaseGameLayer::handleButton(down, button, isPlayer1);
            return;
        }

        auto& st = g_state[isPlayer1 ? 0 : 1];

        if (!down) {
            GJBaseGameLayer::handleButton(down, button, isPlayer1);
            if (st.bufferActive) st.releasedEarly = true;
            return;
        }

        if (!isGroundMode(player) || player->m_isOnGround) {
            st.bufferActive = false;
            GJBaseGameLayer::handleButton(down, button, isPlayer1);
            return;
        }

        if (cfg.lateGrace && st.graceArmed && st.airTime <= cfg.marginSec) {
            double const vyBefore = player->m_yVelocity;
            bool const flipBefore = player->m_isUpsideDown;
            player->m_isOnGround = true;
            GJBaseGameLayer::handleButton(down, button, isPlayer1);

            bool const launched =
                std::abs(player->m_yVelocity - vyBefore) > 1.0 ||
                player->m_isUpsideDown != flipBefore;

            if (launched) player->m_isOnGround = false;
            st.graceArmed = false;
            return;
        }

        GJBaseGameLayer::handleButton(down, button, isPlayer1);
        if (cfg.earlyBuffer && isFalling(player)) {
            st.bufferActive = true;
            st.bufferLeft = cfg.marginSec;
            st.releasedEarly = false;
        }
    }
};

class $modify(IFPlayerObject, PlayerObject) {
    void update(float dt) {
        auto* pl = PlayLayer::get();
        if (!pl || (this != pl->m_player1 && this != pl->m_player2)) {
            PlayerObject::update(dt);
            return;
        }

        bool const isP1 = (this == pl->m_player1);
        auto const cfg = Config::load();
        if (!isActive(cfg, pl, isP1)) {
            PlayerObject::update(dt);
            return;
        }

        auto& st = g_state[isP1 ? 0 : 1];
        bool const before = m_isOnGround;
        PlayerObject::update(dt);

        if (m_isDead) {
            st = PlayerState{};
            return;
        }

        bool const after = m_isOnGround;
        if (after) {
            st.airTime = 0.f;
            st.graceArmed = false;
        } else if (before) {
            st.airTime = 0.f;
            bool const launched = m_isUpsideDown ? (m_yVelocity < -1.0) : (m_yVelocity > 1.0);
            st.graceArmed = !launched;
        } else {
            st.airTime += dt;
        }

        if (st.releasePending) {
            if (--st.releaseDelay <= 0) {
                st.releasePending = false;
                fireJump(pl, false, isP1);
            }
        }

        if (st.bufferActive) {
            if (after) {
                st.bufferActive = false;
                if (st.releasedEarly) {
                    fireJump(pl, true, isP1);
                    st.releasePending = true;
                    st.releaseDelay = 2;
                }
            } else {
                st.bufferLeft -= dt;
                if (st.bufferLeft <= 0.f) st.bufferActive = false;
            }
        }
    }
};

class $modify(IFPlayLayer, PlayLayer) {
    void resetLevel() {
        PlayLayer::resetLevel();
        resetStates();
    }
};
