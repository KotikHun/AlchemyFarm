#include "world/TimeSystem.hpp"
#include <cstdlib>
#include <iomanip>
#include <sstream>

TimeSystem::TimeSystem()
{
    timeInMinutes = 0.f;
    currentDay = 1;
}

void TimeSystem::update(float dt)
{
    if (!isFadingOut && !isFadingIn)
    {
        timeInMinutes += dt * MINUTES_PER_SECOND;
    }

    if (isFadingOut)
    {
        fadeAlpha += fadeSpeed * dt;
        if (fadeAlpha >= 255.f)
        {
            fadeAlpha = 255.f;
            isFadingOut = false;
        }
    }
    else if (isFadingIn)
    {
        fadeAlpha -= fadeSpeed * dt;
        if (fadeAlpha <= 0.f)
        {
            fadeAlpha = 0.f;
            isFadingIn = false;
        }
    }
}

void TimeSystem::advanceDay()
{
    currentDay++;
    timeInMinutes = 0.f; // Просыпаемся ровно в 06:00
    isFadingOut = false;
    isFadingIn = true;
    fadeAlpha = 255.f;
    isRaining = (std::rand() % 100 < 30); // 30% шанс дождя
}

int TimeSystem::getHour() const
{
    int totalHours = 6 + static_cast<int>(timeInMinutes / 60.f);
    if (totalHours >= 24) totalHours -= 24;
    return totalHours;
}

int TimeSystem::getMinute() const
{
    int mins = static_cast<int>(timeInMinutes) % 60;
    // Округляем до ближайших 10 минут, как в Stardew
    return (mins / 10) * 10;
}

std::string TimeSystem::getTimeString() const
{
    int h = getHour();
    int m = getMinute();
    std::ostringstream ss;
    ss << std::setw(2) << std::setfill('0') << h << ":"
       << std::setw(2) << std::setfill('0') << m;
    return ss.str();
}

bool TimeSystem::isCurfew() const
{
    // От 18 часов с момента пробуждения (т.е. с 00:00 до 02:00)
    return timeInMinutes >= (18.f * 60.f);
}

bool TimeSystem::hasPassedOut() const
{
    return timeInMinutes >= MAX_DAY_MINUTES;
}

void TimeSystem::triggerFadeOut()
{
    isFadingOut = true;
    isFadingIn = false;
}

void TimeSystem::triggerFadeIn()
{
    isFadingIn = true;
    isFadingOut = false;
}
