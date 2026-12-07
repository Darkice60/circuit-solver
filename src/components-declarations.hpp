#pragma once

//component class
class Component
{
    //attributes
protected:
    std::string _name;
    std::string _node1, _node2;


public:
    Component(std::string name, std::string node1, std::string node2)
        : _name(name), _node1(node1), _node2(node2) {
    }

    std::string getName() const
    {
        return _name;
    }

    std::tuple<std::string, std::string> getNodes() const
    {
        return std::make_tuple(_node1, _node2);
    }

    void setName(std::string name)
    {
        this->_name = name;
    }

    void setNodes(std::vector<std::string> nodes)
    {
        if (nodes.size() != 2)
        {
            return;
        }
        this->_node1 = nodes[0];
        this->_node2 = nodes[1];
    }

    virtual ~Component() = default;
};

//Resistor class, subclass of Component
class Resistor : public Component
{
    //attributes
private:
    double _resistance;

public:
    //constructor and Accsssors/mutators
    Resistor(std::string name, std::string node1, std::string node2, double resistance)
        : Component(name, node1, node2), _resistance(resistance) {
    }

    double getResistance() const
    {
        return _resistance;
    }

    void setResistance(double resistance)
    {
        this->_resistance = resistance;
    }
};

//CurrentSource class, subclass of Component
class CurrentSource : public Component
{
    //attributes
private:
    double _current;

public:
    //constructor and Accsssors/mutators
    CurrentSource(std::string name, std::string node1, std::string node2, double current)
        : Component(name, node1, node2), _current(current) {
    }

    double getCurrent() const
    {
        return _current;
    }

    void setCurrent(double current)
    {
        this->_current = current;
    }
};

//VoltageSource class, subclass of Component
class VoltageSource : public Component
{
    //attributes
private:
    double _voltage;

public:
    //constructor and Accsssors/mutators
    VoltageSource(std::string name, std::string node1, std::string node2, double voltage)
        : Component(name, node1, node2), _voltage(voltage) {
    }

    double getVoltage() const
    {
        return _voltage;
    }

    void setVoltage(double voltage)
    {
        this->_voltage = voltage;
    }
};

//Capacitor class, subclass of Component
class Capacitor : public Component {
    //attributes
private:
    double _capacitance;
    double _prevVolt = 0.0;
public:
    //constructor and Accsssors/mutators
    Capacitor(std::string name, std::string node1, std::string node2, double capacitance)
        : Component(name, node1, node2), _capacitance(capacitance) {
    }

    double getCapacitance() const
    {
        return _capacitance;
    }

    void setCapacitance(double capacitance)
    {
        this->_capacitance = capacitance;
    }

    double getPrevVolt() const
    {
        return _prevVolt;
    }

    void setPrevVolt(double prevVolt)
    {
        this->_prevVolt = prevVolt;
    }
};

//Inductor class, subclass of Component
class Inductor : public Component {
    //attributes
private:
    double _inductance;
    double _prevCurrent = 0.0;
public:
    //constructor and Accsssors/mutators
    Inductor(std::string name, std::string node1, std::string node2, double inductance)
        : Component(name, node1, node2), _inductance(inductance) {
    }

    double getInductance() const
    {
        return _inductance;
    }

    void setInductance(double inductance)
    {
        this->_inductance = inductance;
    }

    double getPrevCurrent() const
    {
        return _prevCurrent;
    }

    void setPrevCurrent(double prevCurrent)
    {
        this->_prevCurrent = prevCurrent;
    }
};