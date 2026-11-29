#include "shop_view.hpp"

#include <rlgl.h>

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>
#include <vector>

namespace outpost_ui {
namespace {

using game_payments::Coins;
using game_payments::Operation;

constexpr Color background{251, 252, 253, 255};
constexpr Color panel{244, 246, 248, 255};
constexpr Color edge{220, 226, 230, 255};
constexpr Color ink{24, 36, 43, 255};
constexpr Color muted{77, 92, 101, 255};
constexpr Color accent{39, 87, 122, 255};
constexpr Color art_background{223, 235, 244, 255};
constexpr Color success_ink{36, 96, 71, 255};
constexpr Color error_ink{150, 61, 39, 255};
constexpr Color focus_hover{230, 237, 242, 255};
constexpr Color primary_hover{53, 104, 142, 255};
constexpr Color primary_pressed{29, 67, 96, 255};
constexpr Color disabled_fill{223, 229, 234, 255};
constexpr Color disabled_ink{89, 101, 110, 255};

struct Layout {
    Rectangle account;
    Rectangle balance;
    Rectangle inventory;
    Rectangle history;
    Rectangle heading;
    Rectangle status;
    std::array<Rectangle, products.size()> rows;
    std::array<Rectangle, products.size() + 1> buttons;
    float footer_y;
    float content_height;
    bool compact;
};

Layout make_layout() {
    const float width = static_cast<float>(GetScreenWidth());
    const float height = static_cast<float>(GetScreenHeight());
    const bool compact = width < 760.0F;
    const bool tight_rows = width < 900.0F;
    const float side_width = std::clamp(width * .31F, 238.0F, 326.0F);
    const float edge_x = width - side_width;
    const float margin = compact ? 22.0F : 28.0F;
    const float content_top = compact ? 249.0F : 0.0F;
    const float catalog_width = (compact ? width : edge_x) - 2 * margin;
    const float catalog_top = content_top + 122.0F;
    const float row_height = tight_rows ? 76.0F : 83.0F;
    const float status_top = catalog_top + row_height * products.size() + 21.0F;
    const float footer_y = std::max(status_top + 68.0F, height - 44.0F);
    const float content_height = footer_y + 44.0F;
    const float account_x = compact ? margin : edge_x + 23.0F;
    const float account_width = compact ? width - 2 * margin : side_width - 46.0F;

    Layout layout{};
    layout.compact = compact;
    layout.account = compact ? Rectangle{0, 0, width, content_top}
                             : Rectangle{edge_x, 0, side_width, content_height};
    layout.balance = {account_x, 29, account_width, 66};
    layout.heading = {margin, content_top + 30, catalog_width, 68};
    layout.status = {margin, status_top, catalog_width, 43};
    layout.footer_y = footer_y;
    layout.content_height = content_height;
    if (compact) {
        const float half = (account_width - 26.0F) / 2;
        layout.buttons[reward_button] = {width - margin - 186, 37, 186, 41};
        layout.balance.width -= 202;
        layout.inventory = {account_x, 109, half, 131};
        layout.history = {account_x + half + 26, 109, half, 131};
    } else {
        layout.buttons[reward_button] = {account_x, 108, account_width, 41};
        layout.inventory = {account_x, 186, account_width, 120};
        layout.history = {account_x, 314, account_width, 146};
    }

    const float button_width = tight_rows ? 118.0F : 124.0F;
    for (std::size_t i = 0; i < products.size(); ++i) {
        const float y = catalog_top + row_height * i;
        layout.rows[i] = {margin, y, catalog_width, row_height};
        layout.buttons[i + 1] = {margin + catalog_width - button_width, y + (row_height - 40) / 2,
                                 button_width, 40};
    }
    return layout;
}

float scroll_limit(const Layout& layout) {
    return std::max(0.0F, layout.content_height - GetScreenHeight());
}

float input_y(const Layout& layout, float scroll, int index) {
    const Rectangle bounds = layout.buttons[static_cast<std::size_t>(index)];
    return std::clamp(scroll, bounds.y + bounds.height + 10 - GetScreenHeight(), bounds.y - 10);
}

int hit_button(const Layout& layout, Vector2 pointer, float scroll) {
    if (!CheckCollisionPointRec(pointer, {0, 0, static_cast<float>(GetScreenWidth()),
                                          static_cast<float>(GetScreenHeight())})) {
        return no_button;
    }
    pointer.y += scroll;
    for (std::size_t i = 0; i < layout.buttons.size(); ++i) {
        if (CheckCollisionPointRec(pointer, layout.buttons[i])) {
            return static_cast<int>(i);
        }
    }
    return no_button;
}

const char* coins_unit(Coins coins) {
    const auto tens = coins % 100;
    if (tens >= 11 && tens <= 14) {
        return "монет";
    }
    switch (coins % 10) {
    case 1: return "монета";
    case 2:
    case 3:
    case 4: return "монеты";
    default: return "монет";
    }
}

std::string pretty_amount(Coins coins) {
    std::string digits = std::to_string(coins);
    for (int index = static_cast<int>(digits.size()) - 3; index > 0; index -= 3) {
        digits.insert(static_cast<std::size_t>(index), " ");
    }
    return digits;
}

std::string_view product_name(std::string_view id) {
    const auto found = std::find_if(products.begin(), products.end(),
        [id](const Product& product) { return id == product.id; });
    return found == products.end() ? "Предмет" : found->name;
}

float text_width(Font font, const std::string& label, float size) {
    return MeasureTextEx(font, label.c_str(), size, 0).x;
}

void text(Font font, std::string_view label, float x, float y, float size, Color color,
          float available = 0) {
    const std::string value(label);
    if (available > 0) {
        const float measured = text_width(font, value, size);
        if (measured > available) {
            size *= available / measured;
        }
    }
    DrawTextEx(font, value.c_str(), {x, y}, size, 0, color);
}

void rule(float x, float y, float width) {
    DrawRectangleRec({x, y, width, 1}, edge);
}

float corner(Rectangle bounds, float radius) {
    return 2 * radius / std::min(bounds.width, bounds.height);
}

void rounded(Rectangle bounds, float radius, Color color) {
    DrawRectangleRounded(bounds, corner(bounds, radius), 12, color);
}

void outline(Rectangle bounds, float radius, float line, Color color) {
    DrawRectangleRoundedLinesEx(bounds, corner(bounds, radius), 12, line, color);
}

void button(Font font, Rectangle bounds, const std::string& label, bool primary,
            bool enabled, float hover, bool pressed, bool focus) {
    if (focus && enabled) {
        outline({bounds.x - 3, bounds.y - 3, bounds.width + 6, bounds.height + 6}, 10, 2, accent);
    }
    if (pressed) {
        bounds.y += 1;
    }
    const Color base = primary ? accent : background;
    const Color over = primary ? primary_hover : focus_hover;
    const Color down = primary ? primary_pressed : Color{215, 226, 235, 255};
    const Color fill = enabled ? (pressed ? down : ColorLerp(base, over, hover)) : disabled_fill;
    rounded(bounds, 8, fill);
    if (!primary) {
        outline(bounds, 8, 1, edge);
    }
    const float size = 14;
    const float plus_width = primary ? 19.0F : 0.0F;
    const float x = bounds.x + (bounds.width - text_width(font, label, size) - plus_width) / 2;
    const float y = bounds.y + (bounds.height - size) / 2;
    const Color color = enabled ? (primary ? WHITE : ink) : disabled_ink;
    if (primary) {
        const float center_y = bounds.y + bounds.height / 2;
        DrawLineEx({x, center_y}, {x + 10, center_y}, 1.25F, color);
        DrawLineEx({x + 5, center_y - 5}, {x + 5, center_y + 5}, 1.25F, color);
    }
    text(font, label, x + plus_width, y, size, color);
}

void account_contents(const Layout& layout, Font regular, Font semibold, const ShopDisplay& shop) {
    const auto* payments = shop.payments;
    const auto wallet = layout.balance;
    text(regular, "Баланс", wallet.x, wallet.y, 13, muted);
    const auto balance = payments ? pretty_amount(payments->balance()) : "—";
    const std::string unit = payments ? coins_unit(payments->balance()) : "";
    const float max_digits = wallet.width - (unit.empty() ? 0 : 59);
    float digits = 40;
    const float measured = text_width(semibold, balance, digits);
    if (measured > max_digits) {
        digits *= max_digits / measured;
    }
    text(semibold, balance, wallet.x, wallet.y + 22, digits, ink);
    text(regular, unit, wallet.x + text_width(semibold, balance, digits) + 8,
         wallet.y + 22 + std::max(3.0F, digits - 16), 13, muted);

    const auto inventory = layout.inventory;
    auto history = layout.history;
    if (!layout.compact) {
        const std::size_t count = payments ? payments->inventory().size() : 0;
        history.y = inventory.y + 45 + 26 * std::clamp<std::size_t>(count, 1, 3);
    }
    text(semibold, "Инвентарь", inventory.x, inventory.y, 16, ink, inventory.width);
    text(semibold, "Последние операции", history.x, history.y, 16, ink, history.width);

    if (!payments || payments->inventory().empty()) {
        text(regular, payments ? "Предметов пока нет" : "Недоступен",
             inventory.x, inventory.y + 31, 13, muted);
    }
    if (!payments || payments->history().empty()) {
        text(regular, payments ? "Операций пока нет" : "Недоступны",
             history.x, history.y + 31, 13, muted);
    }

    if (!payments) {
        return;
    }
    float y = inventory.y + 32;
    int count = 0;
    for (const auto& [id, quantity] : payments->inventory()) {
        if (count++ == 3) {
            break;
        }
        const auto value = "×" + std::to_string(quantity);
        const float value_width = std::min(text_width(semibold, value, 14), inventory.width / 2);
        text(regular, product_name(id), inventory.x, y, 14, ink, inventory.width - value_width - 10);
        text(semibold, value, inventory.x + inventory.width - value_width, y, 14, muted, value_width);
        y += 26;
    }

    const auto& ledger = payments->history();
    count = 0;
    const float stride = layout.compact ? 23.0F : 31.0F;
    y = history.y + 32;
    for (auto record = ledger.rbegin(); record != ledger.rend() && count < 4; ++record, ++count) {
        const bool incoming = record->operation == Operation::reward;
        const std::string name = incoming ? "Начисление" : "Покупка · " + std::string(product_name(record->item_id));
        const std::string sum = (incoming ? "+" : "−") + pretty_amount(record->amount);
        const float value_width = std::min(text_width(semibold, sum, 14), history.width / 2);
        if (count != 0) {
            rule(history.x, y - 5, history.width);
        }
        text(regular, name, history.x, y, 14, ink, history.width - value_width - 10);
        text(semibold, sum, history.x + history.width - value_width, y, 14,
             incoming ? success_ink : muted, value_width);
        y += stride;
    }
}

void status_area(const Layout& layout, Font regular, const ShopDisplay& shop) {
    const Rectangle box = layout.status;
    const Color color = shop.notice == Notice::success ? success_ink :
        shop.notice == Notice::error ? error_ink : muted;
    rounded(box, 7, ColorLerp(background, color, .085F));
    const Vector2 center{box.x + 18, box.y + box.height / 2};
    DrawCircleLinesV(center, 6, color);
    if (shop.notice == Notice::success) {
        DrawLineEx({center.x - 3, center.y}, {center.x - 1, center.y + 2}, 1, color);
        DrawLineEx({center.x - 1, center.y + 2}, {center.x + 3, center.y - 2}, 1, color);
    } else {
        DrawLineEx({center.x, center.y - 3}, {center.x, center.y + 1}, 1, color);
        DrawCircleV({center.x, center.y + 3}, .7F, color);
    }
    text(regular, shop.message, box.x + 32, box.y + 14, 14, color, box.width - 44);
}

Font font_from(const std::filesystem::path& path, int scale, std::vector<int>& codepoints) {
    if (!std::filesystem::is_regular_file(path)) {
        throw std::runtime_error("Bundled font is missing");
    }
    Font face = LoadFontEx(path.c_str(), scale, codepoints.data(), static_cast<int>(codepoints.size()));
    if (!IsFontValid(face) || face.texture.id == GetFontDefault().texture.id) {
        throw std::runtime_error("Bundled font could not be loaded");
    }
    SetTextureFilter(face.texture, TEXTURE_FILTER_BILINEAR);
    return face;
}

}  // namespace

ShopView::ShopView(const std::filesystem::path& resources) : resources_(resources) {
    try {
        update_fonts();
        for (std::size_t i = 0; i < products.size(); ++i) {
            const auto file = resources_ / (std::string(products[i].id) + ".png");
            icons_[i] = LoadTexture(file.c_str());
            if (!IsTextureValid(icons_[i])) {
                throw std::runtime_error("Inventory illustration could not be loaded");
            }
            SetTextureFilter(icons_[i], TEXTURE_FILTER_BILINEAR);
        }
    } catch (...) {
        release_resources();
        throw;
    }
}

ShopView::~ShopView() {
    release_resources();
}

void ShopView::release_resources() noexcept {
    UnloadFont(regular_);
    UnloadFont(semibold_);
    for (const auto icon : icons_) {
        UnloadTexture(icon);
    }
}

void ShopView::update_fonts() {
    const int size = static_cast<int>(std::lround(44 * std::clamp(GetWindowScaleDPI().x, 1.0F, 3.0F)));
    if (size == atlas_size_) {
        return;
    }
    std::vector<int> codepoints;
    for (int glyph = 32; glyph <= 126; ++glyph) {
        codepoints.push_back(glyph);
    }
    for (int glyph = 0x400; glyph <= 0x451; ++glyph) {
        codepoints.push_back(glyph);
    }
    for (const int glyph : {0x00B7, 0x00D7, 0x2013, 0x2014, 0x2212}) {
        codepoints.push_back(glyph);
    }
    Font next_regular = font_from(resources_ / "Inter-Regular.ttf", size, codepoints);
    Font next_semibold{};
    try {
        next_semibold = font_from(resources_ / "Inter-SemiBold.ttf", size, codepoints);
    } catch (...) {
        UnloadFont(next_regular);
        throw;
    }
    UnloadFont(regular_);
    UnloadFont(semibold_);
    regular_ = next_regular;
    semibold_ = next_semibold;
    atlas_size_ = size;
}

int ShopView::read_input(bool enabled) {
    const auto layout = make_layout();
    scroll_ = std::clamp(scroll_ - GetMouseWheelMove() * 45, 0.0F, scroll_limit(layout));
    if (!enabled || !IsWindowFocused()) {
        pressed_ = no_button;
        return no_button;
    }
    if (IsKeyPressed(KEY_TAB)) {
        const int count = static_cast<int>(layout.buttons.size());
        const bool reverse = IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT);
        focused_ = focused_ == no_button ? (reverse ? count - 1 : 0)
                                        : (focused_ + (reverse ? count - 1 : 1)) % count;
        keyboard_focus_ = true;
        scroll_ = std::clamp(input_y(layout, scroll_, focused_), 0.0F, scroll_limit(layout));
    }
    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER)) {
        return focused_;
    }
    if (IsKeyPressed(KEY_SPACE)) {
        return reward_button;
    }
    for (std::size_t i = 0; i < products.size(); ++i) {
        if (IsKeyPressed(KEY_ONE + static_cast<int>(i))) {
            return static_cast<int>(i) + 1;
        }
    }

    const int hovered = hit_button(layout, GetMousePosition(), scroll_);
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        pressed_ = hovered;
        focused_ = hovered;
        keyboard_focus_ = false;
    }
    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
        const int action = hovered == pressed_ ? pressed_ : no_button;
        pressed_ = no_button;
        return action;
    }
    return no_button;
}

void ShopView::present(const ShopDisplay& shop, const std::filesystem::path& capture) {
    update_fonts();
    const auto layout = make_layout();
    scroll_ = std::clamp(scroll_, 0.0F, scroll_limit(layout));
    const bool enabled = shop.payments != nullptr;
    const int hovered = show_pointer_ ? hit_button(layout, GetMousePosition(), scroll_) : no_button;

    BeginDrawing();
    ClearBackground(background);
    // Keep the backing scale set by BeginDrawing while translating the content.
    rlPushMatrix();
    rlTranslatef(0, -std::round(scroll_), 0);
    DrawRectangleRec(layout.account, panel);
    if (layout.compact) {
        rule(0, layout.account.height - 1, layout.account.width);
    } else {
        DrawRectangleRec({layout.account.x, 0, 1, layout.account.height}, edge);
        rule(layout.balance.x, 166, layout.balance.width);
    }
    account_contents(layout, regular_, semibold_, shop);

    text(semibold_, "Снабжение", layout.heading.x, layout.heading.y, 35, ink);
    text(regular_, "Снаряжение для отряда", layout.heading.x, layout.heading.y + 43, 15, muted);
    rule(layout.rows.front().x, layout.rows.front().y, layout.rows.front().width);
    for (std::size_t i = 0; i < products.size(); ++i) {
        const auto row = layout.rows[i];
        const float icon_y = row.y + (row.height - 52) / 2;
        rounded({row.x, icon_y, 52, 52}, 9, art_background);
        const auto icon = icons_[i];
        DrawTexturePro(icon, {0, 0, static_cast<float>(icon.width), static_cast<float>(icon.height)},
                       {row.x + 5, icon_y + 5, 42, 42}, {}, 0, WHITE);
        const float available = layout.buttons[i + 1].x - row.x - 78;
        text(semibold_, products[i].name, row.x + 66, row.y + 23, 16, ink, available);
        text(regular_, products[i].description, row.x + 66, row.y + 46, 13, muted, available);
        rule(row.x, row.y + row.height, row.width);
    }

    for (std::size_t i = 0; i < layout.buttons.size(); ++i) {
        const auto index = static_cast<int>(i);
        const bool primary = index == reward_button;
        const std::string label = primary ? "Получить 50 монет"
            : "Купить · " + std::to_string(products[i - 1].price);
        const float target = hovered == index ? 1 : 0;
        hover_[i] += (target - hover_[i]) * std::clamp(GetFrameTime() * 19, 0.0F, 1.0F);
        button(semibold_, layout.buttons[i], label, primary, enabled, hover_[i],
               pressed_ == index && hovered == index, keyboard_focus_ && focused_ == index);
    }
    status_area(layout, regular_, shop);
    text(regular_, "1–3  Покупка    ·    Пробел  Начисление    ·    Tab / Enter  Фокус и действие",
         layout.heading.x, layout.footer_y, 12, muted, layout.heading.width);
    rlPopMatrix();

    bool captured = true;
    if (!capture.empty()) {
        rlDrawRenderBatchActive();
        const Image image = LoadImageFromScreen();
        captured = ExportImage(image, capture.c_str());
        UnloadImage(image);
    }
    EndDrawing();
    if (!captured) {
        throw std::runtime_error("Cannot export demo screenshot");
    }
}

void ShopView::scroll_to_end() {
    scroll_ = scroll_limit(make_layout());
}

}  // namespace outpost_ui
