#pragma once

#include <QWidget>

namespace abfgrh {

class AlgorithmsPage : public QWidget {
    Q_OBJECT

public:
    explicit AlgorithmsPage(QWidget* parent = nullptr);

private:
    void setup_ui();
};

} // namespace abfgrh
