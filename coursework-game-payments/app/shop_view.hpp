#pragma once

#include "game_payments/service.hpp"

#include <raylib.h>

#include <array>
#include <filesystem>
#include <string_view>

namespace outpost_ui {

struct Product {
    const char* id;
    const char* name;
    const char* description;
    game_payments::Coins price;
};

inline constexpr std::array<Product, 3> products{{
    {"beacon", "Маяк", "Подать сигнал отряду", 60},
    {"shield", "Щит", "Защитить разведчика", 100},
    {"repair", "Ремкомплект", "Починить снаряжение", 140},
}};

inline constexpr int initial_width = 1016;
inline constexpr int initial_height = 566;
inline constexpr int minimum_width = 560;
inline constexpr int minimum_height = 460;
inline constexpr int reward_button = 0;
inline constexpr int no_button = -1;

enum class Notice { neutral, success, error };

struct ShopDisplay {
    const game_payments::PaymentService* payments;
    std::string_view message;
    Notice notice;
};

class ShopView {
public:
    explicit ShopView(const std::filesystem::path& resources);
    ~ShopView();
    ShopView(const ShopView&) = delete;
    ShopView& operator=(const ShopView&) = delete;

    // Action 0 grants coins; actions 1–3 buy the corresponding catalog item.
    int read_input(bool enabled);
    void present(const ShopDisplay& shop, const std::filesystem::path& capture = {});
    void scroll_to_end();
    void hide_pointer() noexcept { show_pointer_ = false; }

private:
    void update_fonts();
    void release_resources() noexcept;

    std::filesystem::path resources_;
    std::array<Texture2D, products.size()> icons_{};
    std::array<float, products.size() + 1> hover_{};
    Font regular_{};
    Font semibold_{};
    int atlas_size_ = 0;
    int focused_ = no_button;
    int pressed_ = no_button;
    float scroll_ = 0;
    bool keyboard_focus_ = false;
    bool show_pointer_ = true;
};

}  // namespace outpost_ui
