#pragma once

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>

// ============================================
// РЕЗУЛЬТАТ ВЗАИМОДЕЙСТВИЯ ДОМЕНА С МИРОМ
// ============================================
// Позволяет доменной логике сообщать о звуках и всплывающих текстах
// без прямых зависимостей от SoundManager и FloatingText/UI.

enum class GameSoundEvent {
    None,
    Rustle,
    LevelUp,
    Pop
};

struct FeedbackText {
    std::string text;
    sf::Vector2f position;
    sf::Color color = sf::Color::White;
    float duration = 1.6f;
};

struct InteractionFeedback {
    std::vector<GameSoundEvent> sounds;
    std::vector<FeedbackText> texts;

    void addSound(GameSoundEvent s) {
        if (s != GameSoundEvent::None) sounds.push_back(s);
    }

    void addText(const std::string& t, sf::Vector2f pos, sf::Color col, float dur = 1.6f) {
        texts.push_back(FeedbackText{ t, pos, col, dur });
    }
};
