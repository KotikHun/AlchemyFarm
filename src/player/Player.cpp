#include "player/Player.hpp"
#include <cmath>

Player::Player()
{
    shape.setSize({ SIZE, SIZE });
    shape.setFillColor(sf::Color::Transparent);
    shape.setPosition({ 140.f, 140.f });
}

void Player::playAction(PlayerAction action)
{
    currentAction = action;
    isActing = true;
    actionTimer = 0.f;
}

void Player::useEnergy(float amount)
{
    energy -= amount;
    if (energy <= 0.f)
    {
        energy = 0.f;
        isExhausted = true;
    }
}

void Player::restoreEnergy(float amount)
{
    energy += amount;
    if (energy > maxEnergy) energy = maxEnergy;
    if (energy > 15.f) isExhausted = false;
}

void Player::update(float dt,
                    sf::Vector2f moveDir,
                    float boundsWidth,
                    float boundsHeight,
                    const std::vector<sf::FloatRect>& obstacles)
{
    sf::Vector2f pos = shape.getPosition();

    // === Анимация действия инструмента ===
    if (isActing)
    {
        actionTimer += dt;
        if (actionTimer >= ACTION_DURATION)
        {
            isActing = false;
            currentAction = PlayerAction::None;
        }
        else
        {
            return;
        }
    }

    // Таймер баффа скорости
    if (speedBuffTimer > 0.f)
    {
        speedBuffTimer -= dt;
        if (speedBuffTimer <= 0.f)
        {
            speedBuffTimer = 0.f;
            speedBuffMult = 1.4f;
        }
    }

    // Регенерация энергии от ромашковых настоек
    if (regenTimer > 0.f)
    {
        regenTimer -= dt;
        restoreEnergy(regenRate * dt);
        if (regenTimer <= 0.f)
        {
            regenTimer = 0.f;
            regenRate = 0.f;
        }
    }

    float currentSpeed = SPEED;
    if (speedBuffTimer > 0.f)
    {
        currentSpeed *= speedBuffMult;
    }
    else if (isExhausted)
    {
        currentSpeed *= 0.55f;
    }

    float dx = moveDir.x;
    float dy = moveDir.y;

    if (dy < 0.f)      { dirX = 0;  dirY = -1; }
    else if (dy > 0.f) { dirX = 0;  dirY = 1;  }
    if (dx < 0.f)      { dirX = -1; dirY = 0;  }
    else if (dx > 0.f) { dirX = 1;  dirY = 0;  }

    isMoving = (dx != 0.f || dy != 0.f);
    if (isMoving)
    {
        float len = std::sqrt(dx * dx + dy * dy);
        dx = (dx / len) * currentSpeed * dt;
        dy = (dy / len) * currentSpeed * dt;
    }

    auto tryMoveAxis = [&](sf::Vector2f& p, float delta, bool horizontal) {
        if (delta == 0.f) return;
        sf::FloatRect curHit = getHitbox(p);
        sf::Vector2f nextPos = horizontal ? sf::Vector2f{ p.x + delta, p.y } : sf::Vector2f{ p.x, p.y + delta };
        sf::FloatRect nextHit = getHitbox(nextPos);
        for (const auto& obs : obstacles)
        {
            auto newInter = nextHit.findIntersection(obs);
            if (newInter.has_value())
            {
                auto curInter = curHit.findIntersection(obs);
                if (curInter.has_value() && (newInter->size.x * newInter->size.y < curInter->size.x * curInter->size.y))
                {
                    continue; // Unstuck
                }
                return;
            }
        }
        p = nextPos;
    };

    tryMoveAxis(pos, dx, true);
    tryMoveAxis(pos, dy, false);

    float maxX = boundsWidth - SIZE;
    float maxY = boundsHeight - SIZE;
    if (pos.x < 0.f) pos.x = 0.f;
    if (pos.y < 0.f) pos.y = 0.f;
    if (pos.x > maxX) pos.x = maxX;
    if (pos.y > maxY) pos.y = maxY;

    shape.setPosition(pos);

    animTimer += dt * (isMoving ? 8.f : 4.f);
}
