#include "cafe/Catalog.h"
#include "cafe/OrderBook.h"
#include "cafe/Receipt.h"

#include <QApplication>
#include <QByteArray>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileDialog>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QIODevice>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QListWidgetItem>
#include <QMessageBox>
#include <QPushButton>
#include <QSaveFile>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QStandardPaths>
#include <QString>
#include <QTextEdit>
#include <QVBoxLayout>

#include <exception>
#include <memory>
#include <string>
#include <utility>

namespace {

QString text(const std::string& value) {
    return QString::fromUtf8(value.c_str());
}

bool askMenuEntry(QWidget* parent, cafe::CatalogEntry& entry) {
    QDialog dialog(parent);
    dialog.setWindowTitle(entry.name.empty() ? "Новая позиция меню" : "Изменить позицию меню");
    QFormLayout form(&dialog);
    QComboBox type;
    type.addItems({"Блюдо", "Напиток"});
    type.setCurrentIndex(entry.drink ? 1 : 0);
    QLineEdit name(text(entry.name));
    name.setPlaceholderText("Название");
    name.setMaxLength(40);
    QSpinBox price;
    price.setRange(1, 10000);
    price.setValue(entry.price);
    price.setSuffix(" ₽");
    QSpinBox portion;
    portion.setRange(1, 10000);
    portion.setValue(entry.portion);
    QLabel portionLabel("Вес, г");
    QObject::connect(&type, &QComboBox::currentIndexChanged, &dialog,
                     [&](int index) { portionLabel.setText(index == 1 ? "Объём, мл" : "Вес, г"); });
    if (entry.drink) portionLabel.setText("Объём, мл");
    form.addRow("Тип:", &type);
    form.addRow("Название:", &name);
    form.addRow("Цена:", &price);
    form.addRow(&portionLabel, &portion);
    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    QObject::connect(&buttons, &QDialogButtonBox::accepted, &dialog, [&] {
        if (name.text().trimmed().isEmpty()) {
            QMessageBox::warning(&dialog, "Ошибка", "Введите название позиции");
            return;
        }
        dialog.accept();
    });
    QObject::connect(&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    form.addRow(&buttons);
    if (dialog.exec() != QDialog::Accepted) return false;
    entry.drink = type.currentIndex() == 1;
    entry.name = name.text().trimmed().toUtf8().toStdString();
    entry.price = price.value();
    entry.portion = portion.value();
    return true;
}

class CafeWindow final : public QWidget {
public:
    CafeWindow(std::string ordersPath, std::string menuPath)
        : ordersPath_(std::move(ordersPath)), menuPath_(std::move(menuPath)) {
        catalog_.load(menuPath_);
        book_.load(ordersPath_, catalog_.items());
        setupUi();
        refreshMenu(-1);
        const int lastId = book_.orders().empty() ? -1 : book_.orders().back().id();
        refreshOrders(lastId);
    }

private:
    void setupUi() {
        setWindowTitle("Учёт заказов в кафе");
        resize(1160, 690);
        setMinimumSize(960, 560);

        auto* page = new QVBoxLayout(this);
        page->setContentsMargins(18, 18, 18, 18);
        page->setSpacing(12);
        auto* heading = new QLabel("Заказы в кафе");
        heading->setObjectName("heading");
        page->addWidget(heading);

        auto* columns = new QHBoxLayout;
        columns->setSpacing(12);
        page->addLayout(columns, 1);

        auto* menuBox = new QGroupBox("Меню");
        auto* menuLayout = new QVBoxLayout(menuBox);
        menuLayout->addWidget(new QLabel("Блюда и напитки"));
        menuLayout->addWidget(menuList_, 1);
        auto* newMenuRow = new QHBoxLayout;
        newMenuRow->addWidget(newDishButton_);
        newMenuRow->addWidget(newDrinkButton_);
        menuLayout->addLayout(newMenuRow);
        auto* editMenuRow = new QHBoxLayout;
        editMenuRow->addWidget(editMenuButton_);
        editMenuRow->addWidget(hideMenuButton_);
        menuLayout->addLayout(editMenuRow);
        quantity_->setRange(1, 99);
        quantity_->setValue(1);
        quantity_->setPrefix("Кол-во: ");
        auto* addRow = new QHBoxLayout;
        addRow->addWidget(quantity_);
        addRow->addWidget(addButton_, 1);
        menuLayout->addLayout(addRow);
        columns->addWidget(menuBox, 3);

        auto* orderBox = new QGroupBox("Заказы");
        auto* orderLayout = new QVBoxLayout(orderBox);
        orderLayout->addWidget(ordersList_, 2);
        orderLayout->addWidget(newOrderButton_);
        orderLayout->addWidget(new QLabel("Состав выбранного заказа"));
        orderLayout->addWidget(linesList_, 3);
        orderLayout->addWidget(removeButton_);
        orderLayout->addWidget(new QLabel("Скидка для нового заказа"));
        discountPercent_->setRange(0, 100);
        discountPercent_->setSuffix(" %");
        discountName_->setPlaceholderText("Название скидки (необязательно)");
        discountName_->setMaxLength(40);
        orderLayout->addWidget(discountPercent_);
        orderLayout->addWidget(discountName_);
        orderLayout->addWidget(applyDiscountButton_);
        orderLayout->addWidget(statusLabel_);
        orderLayout->addWidget(advanceButton_);
        columns->addWidget(orderBox, 3);

        auto* receiptBox = new QGroupBox("Чек");
        auto* receiptLayout = new QVBoxLayout(receiptBox);
        receipt_->setReadOnly(true);
        receipt_->setFontFamily("Menlo");
        receiptLayout->addWidget(receipt_, 1);
        receiptLayout->addWidget(totalLabel_);
        receiptLayout->addWidget(receiptButton_);
        columns->addWidget(receiptBox, 4);

        auto* bottom = new QHBoxLayout;
        savedLabel_->setToolTip("Файл меню: " + text(menuPath_) +
                                "\nФайл заказов: " + text(ordersPath_));
        bottom->addWidget(savedLabel_, 1);
        bottom->addWidget(saveButton_);
        page->addLayout(bottom);

        setStyleSheet(R"(
            QWidget { background: #f5f7fa; color: #233044; font-size: 14px; }
            QLabel#heading { font-size: 23px; font-weight: bold; color: #18395b; }
            QGroupBox { background: white; border: 1px solid #dce3eb; border-radius: 9px;
                        margin-top: 12px; padding: 14px 9px 9px; font-weight: bold; }
            QGroupBox::title { subcontrol-origin: margin; left: 12px; padding: 0 5px; }
            QListWidget, QTextEdit, QComboBox, QSpinBox, QLineEdit {
                background: white; border: 1px solid #dce3eb; border-radius: 5px; padding: 5px;
            }
            QListWidget::item { padding: 7px 4px; }
            QListWidget::item:selected { background: #dcecff; color: #193b62; }
            QPushButton { background: #e7f0fb; border: 1px solid #c8d9ed; border-radius: 6px;
                          padding: 8px; font-weight: bold; }
            QPushButton:hover { background: #d5e7fc; }
            QPushButton:disabled { background: #f1f3f5; color: #9aa4ae; border-color: #e3e7ec; }
        )");

        connect(newDishButton_, &QPushButton::clicked, this, [this] { addMenuEntry(false); });
        connect(newDrinkButton_, &QPushButton::clicked, this, [this] { addMenuEntry(true); });
        connect(editMenuButton_, &QPushButton::clicked, this, [this] { editMenuEntry(); });
        connect(hideMenuButton_, &QPushButton::clicked, this, [this] { hideMenuEntry(); });
        connect(menuList_, &QListWidget::currentRowChanged, this,
                [this](int) { updateButtons(); });
        connect(newOrderButton_, &QPushButton::clicked, this, [this] {
            try {
                const int id = book_.create().id();
                saveAndRefresh(id);
            } catch (const std::exception& error) { showError(error); }
        });
        connect(ordersList_, &QListWidget::currentRowChanged, this,
                [this](int) { refreshCurrent(); });
        connect(linesList_, &QListWidget::currentRowChanged, this,
                [this](int) { updateButtons(); });
        connect(addButton_, &QPushButton::clicked, this, [this] {
            cafe::Order* order = currentOrder();
            const int index = currentMenuIndex();
            if (!order || index < 0) return;
            try {
                order->add(catalog_.items().at(index), quantity_->value());
                saveAndRefresh(order->id());
            } catch (const std::exception& error) { showError(error); }
        });
        connect(removeButton_, &QPushButton::clicked, this, [this] {
            cafe::Order* order = currentOrder();
            if (!order || linesList_->currentRow() < 0) return;
            try {
                order->remove(static_cast<std::size_t>(linesList_->currentRow()));
                saveAndRefresh(order->id());
            } catch (const std::exception& error) { showError(error); }
        });
        connect(applyDiscountButton_, &QPushButton::clicked, this, [this] {
            cafe::Order* order = currentOrder();
            if (!order) return;
            try {
                const int percent = discountPercent_->value();
                if (percent == 0) {
                    order->setDiscount(std::make_shared<cafe::NoDiscount>());
                } else {
                    QString name = discountName_->text().trimmed();
                    if (name.isEmpty()) name = "Скидка " + QString::number(percent) + "%";
                    order->setDiscount(std::make_shared<cafe::PercentDiscount>(
                        percent, name.toUtf8().toStdString()));
                }
                saveAndRefresh(order->id());
            } catch (const std::exception& error) { showError(error); }
        });
        connect(advanceButton_, &QPushButton::clicked, this, [this] {
            cafe::Order* order = currentOrder();
            if (!order) return;
            try {
                order->advanceStatus();
                saveAndRefresh(order->id());
            } catch (const std::exception& error) { showError(error); }
        });
        connect(saveButton_, &QPushButton::clicked, this, [this] { saveAll(); });
        connect(receiptButton_, &QPushButton::clicked, this, [this] { saveReceipt(); });
    }

    int currentMenuIndex() const {
        const QListWidgetItem* row = menuList_->currentItem();
        return row ? row->data(Qt::UserRole).toInt() : -1;
    }

    cafe::Order* currentOrder() {
        const QListWidgetItem* row = ordersList_->currentItem();
        return row ? book_.find(row->data(Qt::UserRole).toInt()) : nullptr;
    }

    void refreshMenu(int selectedIndex) {
        const QSignalBlocker blocked(menuList_);
        menuList_->clear();
        int selectedRow = -1;
        for (std::size_t index = 0; index < catalog_.size(); ++index) {
            const cafe::CatalogEntry& entry = catalog_.entry(index);
            if (!entry.active) continue;
            auto* row = new QListWidgetItem(
                text(entry.name) + "  ·  " + QString::number(entry.price) + " ₽", menuList_);
            row->setData(Qt::UserRole, static_cast<int>(index));
            row->setToolTip(text(catalog_.items()[index]->description()));
            if (static_cast<int>(index) == selectedIndex) selectedRow = menuList_->count() - 1;
        }
        if (selectedRow < 0 && menuList_->count() > 0) selectedRow = 0;
        menuList_->setCurrentRow(selectedRow);
        updateButtons();
    }

    void addMenuEntry(bool drink) {
        cafe::CatalogEntry entry{drink, "", 100, 200, true};
        if (!askMenuEntry(this, entry)) return;
        try {
            if (entry.drink) catalog_.addDrink(entry.name, entry.price, entry.portion);
            else catalog_.addDish(entry.name, entry.price, entry.portion);
            saveAll();
            refreshMenu(static_cast<int>(catalog_.size() - 1));
        } catch (const std::exception& error) { showError(error); }
    }

    void editMenuEntry() {
        const int index = currentMenuIndex();
        if (index < 0) return;
        cafe::CatalogEntry entry = catalog_.entry(index);
        if (!askMenuEntry(this, entry)) return;
        try {
            catalog_.replace(index, entry.drink, entry.name, entry.price, entry.portion);
            saveAll();
            refreshMenu(static_cast<int>(catalog_.size() - 1));
        } catch (const std::exception& error) { showError(error); }
    }

    void hideMenuEntry() {
        const int index = currentMenuIndex();
        if (index < 0) return;
        try {
            catalog_.deactivate(index);
            saveAll();
            refreshMenu(-1);
        } catch (const std::exception& error) { showError(error); }
    }

    void refreshOrders(int selectedId) {
        const QSignalBlocker blocked(ordersList_);
        ordersList_->clear();
        int selectedRow = -1;
        int row = 0;
        for (const cafe::Order& order : book_.orders()) {
            auto* entry = new QListWidgetItem(
                "№" + QString::number(order.id()) + "  ·  " +
                text(cafe::statusName(order.status())), ordersList_);
            entry->setData(Qt::UserRole, order.id());
            if (order.id() == selectedId) selectedRow = row;
            ++row;
        }
        if (selectedRow < 0 && row > 0) selectedRow = 0;
        ordersList_->setCurrentRow(selectedRow);
        refreshCurrent();
    }

    void refreshCurrent() {
        cafe::Order* order = currentOrder();
        linesList_->clear();
        if (!order) {
            discountPercent_->setValue(0);
            discountName_->clear();
            statusLabel_->setText("Статус: —");
            totalLabel_->setText("К оплате: —");
            receipt_->setPlainText("Нажмите «Новый заказ», затем добавьте позиции из меню.");
            updateButtons();
            return;
        }
        for (const cafe::OrderLine& line : order->lines()) {
            linesList_->addItem(text(line.item->name()) + " × " +
                QString::number(line.quantity) + "  ·  " +
                QString::number(line.item->price() * line.quantity) + " ₽");
        }
        if (!order->lines().empty()) linesList_->setCurrentRow(0);
        discountPercent_->setValue(order->discountPercent());
        discountName_->setText(order->discountPercent() == 0 ? "" : text(order->discountName()));
        statusLabel_->setText("Статус: " + text(cafe::statusName(order->status())));
        totalLabel_->setText("К оплате: " + QString::number(order->total()) + " ₽");
        receipt_->setPlainText(order->lines().empty()
            ? "Добавьте позицию из меню, чтобы увидеть чек."
            : text(cafe::makeReceipt(*order)));
        updateButtons();
    }

    void updateButtons() {
        const cafe::Order* order = currentOrder();
        const bool editable = order && order->status() == cafe::OrderStatus::New;
        editMenuButton_->setEnabled(currentMenuIndex() >= 0);
        hideMenuButton_->setEnabled(currentMenuIndex() >= 0);
        addButton_->setEnabled(editable && currentMenuIndex() >= 0);
        removeButton_->setEnabled(editable && linesList_->currentRow() >= 0);
        discountPercent_->setEnabled(editable);
        discountName_->setEnabled(editable);
        applyDiscountButton_->setEnabled(editable);
        advanceButton_->setEnabled(order && !order->lines().empty() &&
            order->status() != cafe::OrderStatus::Completed);
        receiptButton_->setEnabled(order && !order->lines().empty());
    }

    void saveAll() {
        try {
            catalog_.save(menuPath_);
            book_.save(ordersPath_, catalog_.items());
            savedLabel_->setText("Меню и заказы сохранены на компьютере");
        } catch (const std::exception& error) {
            savedLabel_->setText("Не удалось сохранить данные");
            showError(error);
        }
    }

    void saveAndRefresh(int selectedId) {
        saveAll();
        refreshOrders(selectedId);
    }

    void saveReceipt() {
        const cafe::Order* order = currentOrder();
        if (!order || order->lines().empty()) return;
        const QString path = QFileDialog::getSaveFileName(this, "Сохранить чек",
            "check_" + QString::number(order->id()) + ".txt", "Текстовый файл (*.txt)");
        if (path.isEmpty()) return;
        QSaveFile file(path);
        const QByteArray bytes = text(cafe::makeReceipt(*order)).toUtf8();
        if (!file.open(QIODevice::WriteOnly) ||
            file.write(bytes) != bytes.size() || !file.commit()) {
            QMessageBox::warning(this, "Ошибка", "Не удалось сохранить чек");
        }
    }

    void showError(const std::exception& error) {
        QMessageBox::warning(this, "Ошибка", text(error.what()));
    }

    cafe::OrderBook book_;
    cafe::Catalog catalog_;
    std::string ordersPath_;
    std::string menuPath_;
    QListWidget* menuList_ = new QListWidget;
    QListWidget* ordersList_ = new QListWidget;
    QListWidget* linesList_ = new QListWidget;
    QSpinBox* quantity_ = new QSpinBox;
    QSpinBox* discountPercent_ = new QSpinBox;
    QLineEdit* discountName_ = new QLineEdit;
    QTextEdit* receipt_ = new QTextEdit;
    QLabel* statusLabel_ = new QLabel;
    QLabel* totalLabel_ = new QLabel;
    QLabel* savedLabel_ = new QLabel("Меню и заказы сохраняются автоматически");
    QPushButton* newDishButton_ = new QPushButton("Новое блюдо");
    QPushButton* newDrinkButton_ = new QPushButton("Новый напиток");
    QPushButton* editMenuButton_ = new QPushButton("Изменить");
    QPushButton* hideMenuButton_ = new QPushButton("Убрать из меню");
    QPushButton* addButton_ = new QPushButton("Добавить в заказ");
    QPushButton* removeButton_ = new QPushButton("Удалить позицию");
    QPushButton* newOrderButton_ = new QPushButton("Новый заказ");
    QPushButton* applyDiscountButton_ = new QPushButton("Применить скидку");
    QPushButton* advanceButton_ = new QPushButton("Следующий статус");
    QPushButton* receiptButton_ = new QPushButton("Сохранить чек");
    QPushButton* saveButton_ = new QPushButton("Сохранить данные");
};

} // namespace

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setApplicationName("CafeOrders");
    const QString directory = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (directory.isEmpty()) {
        QMessageBox::critical(nullptr, "Ошибка", "Не найдена папка для хранения данных");
        return 1;
    }
    const QDir folder(directory);
    try {
        CafeWindow window(folder.filePath("orders.txt").toUtf8().toStdString(),
                          folder.filePath("menu.txt").toUtf8().toStdString());
        window.show();
        return app.exec();
    } catch (const std::exception& error) {
        QMessageBox::critical(nullptr, "Ошибка загрузки данных", text(error.what()));
        return 1;
    }
}
