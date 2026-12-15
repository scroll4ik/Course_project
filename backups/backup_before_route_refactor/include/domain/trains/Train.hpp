#pragma once

#include <iostream>
#include <string>

#include "domain/trains/TrainTypes.hpp"

namespace domain {

class Train {
public:
    Train();
    Train(int id, const std::string& name, double speed);
    virtual ~Train() noexcept = default;

    int getId() const noexcept;
    const std::string& getName() const noexcept;
    double getSpeed() const noexcept;

    void setId(int id);
    void setName(const std::string& name);
    void setSpeed(double speed);

    virtual TrainKind kind() const noexcept;

    // Печатает только ячейки заголовка своего слоя (без рамки и без '\n')
    virtual void printTableHeader(std::ostream& os) const;

    // Файловая сериализация, тоже послойно
    virtual void writeText(std::ostream& os) const;
    virtual void readText(std::istream& is);

    // Изменение полей: метод сам спрашивает, что менять
    virtual void edit();
    
    friend std::ostream& operator<<(std::ostream& os, const Train& t);
    friend std::istream& operator>>(std::istream& is, Train& t);

private:
    int id;
    std::string name;
    double speed;
};

} // namespace domain