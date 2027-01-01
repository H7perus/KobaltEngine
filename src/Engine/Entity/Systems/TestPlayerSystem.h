#pragma once

#include "BasicTypeAliases.h"
#include "Client/Audio/PlaySoundFile.h"
#include "Engine/Entity/Components/PlayerComponent.h"
#include "Engine/Entity/EntityStore.h"
#include "Engine/Entity/EntityWorldSystem.h"
#include "Engine/Entity/Globals.h"
#include "System/System.h"
#include <cstdlib>


namespace KE::Entity
{
inline TraceHit TracePlayer(const TraceMesh& mesh, const glm::dvec3& feet, const glm::vec3& delta)
{
    return mesh.TraceBox(feet + glm::dvec3(0, 0, 0.9), delta, {0.4f, 0.4f, 0.9f});
}

// fraction that stops 1 mm in front of the surface
inline float SafeFraction(const TraceHit& hit, const glm::vec3& delta)
{
    return std::max(0.f, hit.fraction + 0.001f / glm::dot(delta, hit.normal)); // the dot is negative
}

inline void Accelerate(glm::vec3& velocity, const glm::vec3& wishDir, float wishSpeed, float maxSpeed, float accel,
                       float dt)
{
    const float missing = maxSpeed - glm::dot(velocity, wishDir);
    if (missing > 0.f)
        velocity += wishDir * std::min(accel * wishSpeed * dt, missing);
}

inline void SlideMove(const TraceMesh& mesh, glm::dvec3& pos, glm::vec3& velocity, float time)
{
    for (int i = 0; i < 4; i++)
    {
        const glm::vec3 delta = velocity * time;
        const TraceHit  hit   = TracePlayer(mesh, pos, delta);
        if (hit.fraction == 1.f)
        {
            pos += delta;
            return;
        }

        const float fraction = SafeFraction(hit, delta);
        pos += delta * fraction;
        time *= 1.f - fraction;
        velocity -= hit.normal * glm::dot(velocity, hit.normal);
    }
}

class TestPlayerSystem : public EntityWorldSystem
{
    KE_REFLECT(TestPlayerSystem)

    EntityStoreBase* ent        = nullptr;
    PlayerComponent* playerComp = nullptr;

  public:
    void AddEntity(EntityStoreBase& store, PlayerComponent& playerComp)
    {
        ent              = &store;
        this->playerComp = &playerComp;
    }

    void Execute(const Globals& globals)
    {
        auto& forward = playerComp->view.forward;
        auto& up      = playerComp->view.up;

        glm::ivec2 accumMouse(0);

        for (auto& input : globals.inputs)
        {
            accumMouse += input.mouseDelta;
        }


        float yaw   = glm::degrees(atan2(forward.y, forward.x));
        float pitch = glm::degrees(asin(forward.z));

        yaw -= accumMouse.x * 0.05;
        pitch -= accumMouse.y * 0.05;

        pitch = std::clamp(pitch, -89.f, 89.f);

        playerComp->view.SetAnglesEuler(yaw, pitch);

        const auto& keys = globals.inputs.back().keyboardButtons;

        playerComp->inputState = glm::vec2(float(keys[SDL_SCANCODE_D]) - float(keys[SDL_SCANCODE_A]),
                                           float(keys[SDL_SCANCODE_W]) - float(keys[SDL_SCANCODE_S]));

        // the first segment holds the state from before this tick, so every press shows up exactly once
        for (size_t i = 1; i < globals.inputs.size(); i++)
        {
            if (globals.inputs[i].keyboardButtons[SDL_SCANCODE_X] &&
                !globals.inputs[i - 1].keyboardButtons[SDL_SCANCODE_X])
                playerComp->noclip = !playerComp->noclip;
        }

        constexpr float noclipSpeed = 10.f;

        constexpr float gravity   = 20.f;  // 800
        constexpr float runSpeed  = 6.25f; // 250
        constexpr float jumpSpeed = 7.55f; // 302, jumps 57 units high
        constexpr float friction  = 5.2f;
        constexpr float stopSpeed = 1.875f; // 75
        constexpr float accel     = 5.5f;
        constexpr float airAccel  = 12.f;
        constexpr float airCap    = 0.75f; // 30

        const float dt       = float(globals.dt);
        auto&       pos      = ent->GetEntity().transform_.position_;
        auto&       velocity = playerComp->velocity;

        if (playerComp->noclip)
        {
            velocity =
                (forward * playerComp->inputState.y + glm::cross(forward, up) * playerComp->inputState.x) * noclipSpeed;
            pos += velocity * dt;
            return;
        }

        const auto& mesh = *globals.collision;

        // ground: look 2 units down, unless we're moving up quickly
        bool grounded = false;
        if (velocity.z < 3.5f)
        {
            const glm::vec3 down(0, 0, -0.05f);
            const TraceHit  hit = TracePlayer(mesh, pos, down);
            if (hit.fraction < 1.f && hit.normal.z >= 0.7f)
            {
                grounded = true;
                pos += down * SafeFraction(hit, down);

                if (velocity.z < -5.f)
                {
                    PlaySoundFile("../../../../../assets/audio/pl_step1.wav", 1.f, 0.85f);
                    PlaySoundFile("../../../../../assets/audio/pl_step2.wav", 1.f, 0.8f);
                }
                velocity.z = 0;
            }
        }

        if (grounded && keys[SDL_SCANCODE_SPACE])
        {
            velocity.z = jumpSpeed;
            grounded   = false;
        }

        if (grounded)
        {
            const float speed = glm::length(velocity);
            if (speed > 0.f)
                velocity *= std::max(0.f, speed - std::max(speed, stopSpeed) * friction * dt) / speed;
        }

        // walking only depends on yaw
        const float     yawRad = glm::radians(yaw);
        const glm::vec3 flatForward(cos(yawRad), sin(yawRad), 0);
        const glm::vec3 flatRight(sin(yawRad), -cos(yawRad), 0);

        const glm::vec3 wish = flatForward * playerComp->inputState.y + flatRight * playerComp->inputState.x;
        if (glm::length(wish) > 0.f)
        {
            const glm::vec3 wishDir = glm::normalize(wish);
            if (grounded)
                Accelerate(velocity, wishDir, runSpeed, runSpeed, accel, dt);
            else
                Accelerate(velocity, wishDir, runSpeed, airCap, airAccel, dt);
        }

        // half the gravity before and half after the move, as Source does
        if (!grounded)
            velocity.z -= gravity * dt * 0.5f;

        const float zBefore = velocity.z;
        SlideMove(mesh, pos, velocity, dt);

        if (velocity.z - zBefore > 5.f) // the floor stopped our fall
        {
            PlaySoundFile("../../../../../assets/audio/pl_step1.wav", 1.f, 0.85f);
            PlaySoundFile("../../../../../assets/audio/pl_step2.wav", 1.f, 0.8f);
        }
        playerComp->timeToStep -= float(globals.dt) * 0.5;

        playerComp->timeToStep +=
            float(globals.dt) * 3.8 * grounded * glm::length(glm::vec2(velocity.x, velocity.y)) / runSpeed;

        playerComp->timeToStep = std::clamp(playerComp->timeToStep, 0.f, 1.f);

        if (playerComp->timeToStep == 1.f)
        {
            PlaySoundFile("../../../../../assets/audio/pl_step" + std::to_string(rand() % 4 + 1) + ".wav");
            playerComp->timeToStep = 0;
        }

        if (!grounded)
            velocity.z -= gravity * dt * 0.5f;
    }
};
} // namespace KE::Entity