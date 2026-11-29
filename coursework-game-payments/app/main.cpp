#include "game_payments/json_store.hpp"
#include "shop_view.hpp"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include <string_view>

namespace fs = std::filesystem;
using namespace game_payments;
using namespace outpost_ui;

namespace {

constexpr Coins reward_amount = 50;

const char* status_message(Result result) {
    switch (result) {
    case Result::success: return "Изменения сохранены";
    case Result::invalid_id: return "Недопустимый идентификатор операции";
    case Result::duplicate: return "Эта операция уже проведена";
    case Result::invalid_amount: return "Эту сумму нельзя начислить";
    case Result::unknown_item: return "Товар отсутствует в каталоге";
    case Result::invalid_price: return "Цена товара некорректна";
    case Result::insufficient_funds: return "Недостаточно монет для покупки";
    case Result::storage_error: return "Ошибка записи. Баланс и инвентарь прежние";
    }
    return "Ошибка операции";
}

class Shop {
public:
    PaymentService* payments = nullptr;

    ShopDisplay display() const {
        return {payments, message_, notice_};
    }

    void loaded() {
        if (!payments->history().empty()) {
            message_ = "Сохранение загружено. Баланс и предметы восстановлены.";
            notice_ = Notice::success;
        }
    }

    void unavailable() {
        message_ = "Сохранение недоступно. Закройте другое окно или проверьте файл.";
        notice_ = Notice::error;
    }

    Result reward() {
        const auto result = payments->reward(request_id(), reward_amount);
        set_status(result, "Начислено 50 монет.");
        return result;
    }

    Result buy(std::size_t index) {
        const auto& product = products[index];
        const auto result = payments->buy(request_id(), product.id);
        if (result == Result::insufficient_funds) {
            message_ = std::string(status_message(result)) + ". Не хватает: " +
                       std::to_string(product.price - payments->balance()) + ".";
            notice_ = Notice::error;
        } else {
            set_status(result, std::string(product.name) + " добавлен в инвентарь.");
        }
        return result;
    }

private:
    std::string request_id() const {
        const auto& history = payments->history();
        auto sequence = history.size() + 1;
        for (;;) {
            const auto id = "outpost-" + std::to_string(sequence++);
            const auto used = std::find_if(history.begin(), history.end(),
                [&](const auto& entry) { return entry.id == id; });
            if (used == history.end()) {
                return id;
            }
        }
    }

    void set_status(Result result, std::string success) {
        message_ = result == Result::success ? std::move(success) : status_message(result);
        notice_ = result == Result::success ? Notice::success : Notice::error;
    }

    std::string message_ = "Получите монеты и выберите предмет.";
    Notice notice_ = Notice::neutral;
};

fs::path resource_directory() {
    auto executable = fs::path(GetApplicationDirectory());
    if (!executable.has_filename()) {
        executable = executable.parent_path();
    }
    return executable.parent_path() / "Resources";
}

void check(bool expectation, const char* error) {
    if (!expectation) {
        throw std::runtime_error(error);
    }
}

void run_scenario(std::string_view name, Shop& shop, ShopView& view, const fs::path& screenshots) {
    auto record = [&](const char* filename) {
        view.present(shop.display());
        view.present(shop.display(), screenshots.empty() ? fs::path{} : screenshots / filename);
    };
    auto* payments = shop.payments;
    if (name == "first") {
        check(payments && payments->history().empty(), "Expected a clean profile");
        record("01-shop.png");
        check(shop.reward() == Result::success && payments->balance() == 50, "Expected balance 50");
        check(shop.buy(0) == Result::insufficient_funds && payments->balance() == 50 &&
              payments->inventory().empty() && payments->history().size() == 1,
              "Insufficient balance did not leave the state intact");
        record("02-insufficient.png");
        check(shop.reward() == Result::success && shop.buy(0) == Result::success &&
              payments->balance() == 40 && payments->inventory().at("beacon") == 1 &&
              payments->history().size() == 3, "Expected the beacon purchase");
        record("03-purchased.png");
    } else if (name == "restore" || name == "compact") {
        check(payments && payments->balance() == 40 && payments->inventory().at("beacon") == 1 &&
              payments->history().size() == 3, "Restored state differs");
        check(payments->buy("outpost-3", "beacon") == Result::duplicate && payments->balance() == 40,
              "Restored purchase was applied twice");
        if (name == "compact") {
            SetWindowSize(620, 540);
            for (int i = 0; i < 5 && GetScreenWidth() != 620; ++i) {
                view.present(shop.display());
            }
            check(GetScreenWidth() == 620 && GetScreenHeight() == 540, "Window did not resize");
            record("06-compact-wallet.png");
            view.scroll_to_end();
            record("07-compact-catalog.png");
        } else {
            record("04-restored.png");
        }
    } else if (name == "damaged") {
        check(payments == nullptr, "Invalid file loaded");
        record("05-damaged.png");
    } else {
        throw std::runtime_error("Unknown scenario");
    }
    std::cout << "Demo " << name << ": PASS (" << GetScreenWidth() << 'x' << GetScreenHeight()
              << " logical; " << GetRenderWidth() << 'x' << GetRenderHeight() << " framebuffer)\n";
}

struct WindowGuard {
    ~WindowGuard() { CloseWindow(); }
};

}  // namespace

int main(int argc, char* argv[]) {
    try {
        fs::path save_file;
        fs::path screenshots;
        std::string_view scenario;
        for (int i = 1; i < argc; ++i) {
            const std::string_view flag(argv[i]);
            if (++i == argc) {
                throw std::runtime_error("Missing argument value");
            }
            if (flag == "--save") {
                save_file = argv[i];
            } else if (flag == "--scenario") {
                scenario = argv[i];
            } else if (flag == "--screens") {
                screenshots = argv[i];
            } else {
                throw std::runtime_error("Unknown argument");
            }
        }
        if (save_file.empty()) {
            if (const auto* directory = std::getenv("HOME"); directory && scenario.empty()) {
                save_file = fs::path(directory) / "Library/Application Support/Outpost/shop.json";
            } else {
                throw std::runtime_error("Specify --save PATH");
            }
        }
        if (!screenshots.empty()) {
            fs::create_directories(screenshots);
        }
        std::vector<Item> catalog;
        for (const auto& product : products) {
            catalog.push_back({product.id, product.price});
        }
        Shop shop;
        std::unique_ptr<JsonStore> store;
        std::unique_ptr<PaymentService> payments;
        try {
            store = std::make_unique<JsonStore>(save_file);
            payments = std::make_unique<PaymentService>(std::move(catalog), *store);
            shop.payments = payments.get();
            shop.loaded();
        } catch (const StorageError& error) {
            std::cerr << error.what() << '\n';
            shop.unavailable();
        }

        SetTraceLogLevel(LOG_WARNING);
        SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_WINDOW_HIGHDPI);
        InitWindow(initial_width, initial_height, "Форпост");
        if (!IsWindowReady()) {
            throw std::runtime_error("Cannot initialize the graphics window");
        }
        const WindowGuard window;
        SetWindowMinSize(minimum_width, minimum_height);
        SetTargetFPS(60);
        ShopView view(resource_directory());

        if (!scenario.empty()) {
            HideCursor();
            view.hide_pointer();
            run_scenario(scenario, shop, view, screenshots);
        } else {
            SetExitKey(KEY_ESCAPE);
            while (!WindowShouldClose()) {
                const int action = view.read_input(shop.payments != nullptr);
                if (action == reward_button) {
                    shop.reward();
                } else if (action > reward_button) {
                    shop.buy(static_cast<std::size_t>(action - 1));
                }
                view.present(shop.display());
            }
        }
        return 0;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
