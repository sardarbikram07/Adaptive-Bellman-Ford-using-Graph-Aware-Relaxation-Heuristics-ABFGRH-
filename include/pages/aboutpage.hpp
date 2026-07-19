#pragma once

#include <QWidget>

namespace abfgrh {

class AboutPage : public QWidget {
    Q_OBJECT

public:
    explicit AboutPage(QWidget* parent = nullptr);

private:
    void setup_ui();
};

} // namespace abfgrh
