/*
Darkice60
main.cpp file for circuit-solver
*/
//include headers
#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <cstdlib>
#include <cctype>
#include <memory>
#include <sstream>
#include <unordered_map>
#include <cmath>
#include <tuple>
#include <utility>
#include <stdexcept>

//for intellisense loading on VSCode with MSVC
#ifdef __INTELLISENSE__
#include "components-declarations.hpp"
#else
import components;
#endif

//declare global time incremewnts and stops with default values 0.1 and 0.5
double timeIncrement = 0.1;
double timeStop = 0.5;
//controls if UIC is on or not
bool UIC = false;

//Struct that holds the matrices for the MNA where A * x = b
struct System {
	std::vector<std::vector<double>> A;
	std::vector<double> b;
};

//solves the matrix by Gaussian elimation with partial pivoting
std::vector<double> solve(const System& system) {
	//get the A and b matricers from System
	const auto& A = system.A;
	const auto& b = system.b;

	int size = b.size();

	//create a new x vector with size size filled with 0.0
	std::vector<double> x(size, 0.0);

	//create a new augmented matrix of A & b
	std::vector<std::vector<double>> augmented(size, std::vector<double>(size + 1, 0.0));
	//loop to load augmented
	for (int i = 0; i < size; i++) {
		for (int j = 0; j < size; j++) {
			augmented[i][j] = A[i][j];
		}
		augmented[i][size] = b[i];
	}

	//for the size of the matrix
	for (int i = 0; i < size; i++) {
		//assume the highest row is at i
		int maxRow = i;
		//for i +1 to size pf the matrix
		for (int j = i + 1; j < size; j++) {
			//then see if at j it is cgrerater than the previous max row
			if (std::abs(augmented[j][i]) > std::abs(augmented[maxRow][i])) {
				//if so the new maxrow is j
				maxRow = j;
			}
		}

		//if the maxrow is not i, then swap them
		if (maxRow != i) {
			std::swap(augmented[i], augmented[maxRow]);
		}

		//check if the matrix is singualr, if it is throw an error
		if (std::abs(augmented[i][i]) < 1e-12) {
			throw std::runtime_error("Singular Matrix: Pivot is 0 or sufficiently close to 0.");
		}

		//from i +1 to size
		for (int k = i + 1; k < size; k++) {
			//calculate the multiplier for gaussian elimeatination
			double multiplier = augmented[k][i] / augmented[i][i];
			//for i to size (inclu)
			for (int j = i; j <= size; j++) {
				//subrtract the rwo by the multiplier * the element at [i][j]
				augmented[k][j] -= multiplier * augmented[i][j];
				//(eleimantyes the row)
			}
		}
	}

	//back substitute
	//for size - 1 to 0
	for (int i = size - 1; i >= 0; i--) {
		//check if the matrix is singualr, if it is throw an error
		if (std::abs(augmented[i][i]) < 1e-12) {
			throw std::runtime_error("Singular Matrix: Pivot is 0 or sufficiently close to 0.");
		}
		//the sum starts at [i][size]
		double sum = augmented[i][size];
		//for i + 1 to size
		for (int j = i + 1; j < size; j++) {
			//subtratc the other elements multiplied by x[j] on [i]
			sum -= augmented[i][j] * x[j];
		}
		//complete the back substitution
		x[i] = sum / augmented[i][i];
	}

	//return the solution matrix
	return x;
}

//updates capacitors after each MNA loop
void updateCapacitors(const std::vector<std::unique_ptr<Component>>& comps, const std::unordered_map<std::string, int>& nodes, const std::vector<double>& x) {
	//for all elements in comps
	for (const auto& comp : comps) {
		//if the elemnety is a capacitor
		if (auto* capacitor = dynamic_cast<Capacitor*>(comp.get())) {
			//get its nodes
			auto [node1, node2] = capacitor->getNodes();
			//sget new voltages
			double v1 = (node1 == "0") ? 0.0 : x[nodes.at(node1)];
			double v2 = (node2 == "0") ? 0.0 : x[nodes.at(node2)];
			//set a new previosu volatage
			capacitor->setPrevVolt(v1 - v2);
		}
	}
}

//updates inductors after each MNA loop
void updateInductors(const std::vector<std::unique_ptr<Component>>& comps, const std::unordered_map<std::string, int>& nodes, const std::vector<double>& x) {
	//set the initial branch index eqwual to the number of nodes (as it is)
	int branchIndex = nodes.size();
	//for all elements in comps
	for (const auto& comp : comps) {
		//if the element is a voltage source, step the branch index
		if (dynamic_cast<VoltageSource*>(comp.get())) {
			branchIndex++;
		}
		//if it is an inductor
		else if (auto* inductor = dynamic_cast<Inductor*>(comp.get())) {
			//set a new prevuious current ans step the branch index
			inductor->setPrevCurrent(x[branchIndex]);
			branchIndex++;
		}
	}
}

//constructs the matrix (system)
System constructMatrix(const std::vector<std::unique_ptr<Component>>& comps, const std::unordered_map<std::string, int>& nodes, bool isDC = false) {
	//get the initial size of the MNA Array as the nodes siz and init m for voltage sources/branch currents
	int n = nodes.size();
	int m = 0;
	//for all elemnst in comps
	for (const auto& comp : comps) {
		//if the type is a voltage source or inductor, incremnt m by 1
		if (dynamic_cast<VoltageSource*>(comp.get()) || dynamic_cast<Inductor*>(comp.get())) {
			m++;
		}
	}

	//the size of A is n + m
	int size = m + n;
	//declare i1 and i2 for index variables
	int i1, i2;
	//set the initial branch index to n
	int branchIndex = n;
	//create 2 empty matrices for A and b in MNA 
	std::vector<std::vector<double>> A(size, std::vector<double>(size, 0.0));
	std::vector<double> b(size, 0);

	//for all elements in comps
	for (const auto& comp : comps) {
		//if the componenet is a Resistor
		if (auto* resistor = dynamic_cast<Resistor*>(comp.get())) {
			//get teh reistsors conductance
			double g = 1.0 / resistor->getResistance();

			//get the nodes of the resistor
			auto [node1, node2] = resistor->getNodes();

			//if node1 isnt gnd, stamp the conducatnce at the corresponding place on the coeffcient matrix
			if (node1 != "0") {
				i1 = nodes.at(node1);
				A[i1][i1] += g;
			}

			//if node2 isnt gnd, stamp the conducatnce at the corresponding place on the coeffcient matrix
			if (node2 != "0") {
				i2 = nodes.at(node2);
				A[i2][i2] += g;
			}

			//if node1 & node2 arent gnd, stamp the conducatnce at the corresponding places on the coeffcient matrix
			if (node1 != "0" && node2 != "0") {
				i1 = nodes.at(node1);
				i2 = nodes.at(node2);
				A[i1][i2] -= g;
				A[i2][i1] -= g;
			}
		}
		//if the component is a currentSource
		else if (auto* currentSource = dynamic_cast<CurrentSource*>(comp.get())) {
			//get the current of the source 
			double current = currentSource->getCurrent();

			//get the nodes of the source
			auto [node1, node2] = currentSource->getNodes();

			//if node 1 is not gnd, stamp the current into the corresponding place on the b vector
			if (node1 != "0") {
				i1 = nodes.at(node1);
				b[i1] -= current;
			}

			//if node 2 is not gnd, stamp the current into the corresponding place on the b vector
			if (node2 != "0") {
				i2 = nodes.at(node2);
				b[i2] += current;
			}
		}
		//if the component is a voltageSource
		else if (auto* voltageSource = dynamic_cast<VoltageSource*>(comp.get())) {
			//get the voltage
			double voltage = voltageSource->getVoltage();

			//get its nodes
			auto [node1, node2] = voltageSource->getNodes();

			//if node1 isnt gnd, stamp 1 into the corresponding place
			if (node1 != "0") {
				i1 = nodes.at(node1);
				A[i1][branchIndex] += 1.0;
				A[branchIndex][i1] += 1.0;
			}

			//if node2 isnt gnd, stamp -1 into the corresponding place
			if (node2 != "0") {
				i2 = nodes.at(node2);
				A[i2][branchIndex] -= 1.0;
				A[branchIndex][i2] -= 1.0;
			}

			//add the volatge to the b vector
			b[branchIndex] += voltage;
			//iterate the branch index variable for the next voltage source/inductor
			branchIndex++;
		}
		//if the componenet is a capacitor
		else if (auto* capacitor = dynamic_cast<Capacitor*>(comp.get())) {
			//if it is at a DC state, skip this iteration
			if (isDC) {
				continue;
			}
			//get its conductatnce
			double g = (capacitor->getCapacitance() / timeIncrement);
			//get its nodes
			auto [node1, node2] = capacitor->getNodes();

			//get its previous voltage and equlavelanet current
			double prevVolt = capacitor->getPrevVolt();
			//calc the equivalent current
			double iEq = g * prevVolt;

			//if node 1 isnt gnd, stamp the conducatnce and current
			if (node1 != "0") {
				i1 = nodes.at(node1);
				A[i1][i1] += g;
				b[i1] += iEq;
			}

			//if node 2 isnt gnd, stamp the conducatnce and current
			if (node2 != "0") {
				i2 = nodes.at(node2);
				A[i2][i2] += g;
				b[i2] -= iEq;
			}

			//if both nodes arent gnd, stamp conducnatnces
			if (node1 != "0" && node2 != "0") {
				i1 = nodes.at(node1);
				i2 = nodes.at(node2);
				A[i1][i2] -= g;
				A[i2][i1] -= g;
			}
		}
		//if the component is an inductor
		else if (auto* inductor = dynamic_cast<Inductor*>(comp.get())) {
			//get the nodes
			auto [node1, node2] = inductor->getNodes();

			//if node1 is gnd, stamp 1 into teh approiate spots
			if (node1 != "0") {
				i1 = nodes.at(node1);
				A[i1][branchIndex] += 1.0;
				A[branchIndex][i1] += 1.0;
			}

			//if node2 is gnd, stamp -1 into the appropriate spots
			if (node2 != "0") {
				i2 = nodes.at(node2);
				A[i2][branchIndex] -= 1.0;
				A[branchIndex][i2] -= 1.0;
			}

			//if the state isnt DC
			if (!isDC) {
				//get the equivalent resistance
				double rEq = (inductor->getInductance() / timeIncrement);
				//stamp them in to A and b
				A[branchIndex][branchIndex] -= rEq;
				b[branchIndex] -= rEq * inductor->getPrevCurrent();
			}
			//icrement the branchindex
			branchIndex++;
		}
	}
	//return the system
	return System{ A, b };
}

//find the total number and name of nodes in a ciurcuit
std::unordered_map<std::string, int> findNodes(const std::vector<std::unique_ptr<Component>>& comps) {
	//create an unordered map of nodes
	std::unordered_map<std::string, int> nodes;
	//init an index var for the unordered map
	int i = 0;
	//for all elements in comps
	for (const auto& comp : comps) {
		//get its nodes
		auto [node1, node2] = comp->getNodes();
		//for the nodes
		for (const auto& node : { node1, node2 }) {
			//if the node is 0 (gnd), continue
			if (node == "0") {
				continue;
			}
			//if the node is not already in the map
			if (!nodes.contains(node)) {
				//add it to i+1
				nodes[node] = i++;
			}
		}
	}
	//return the node map
	return nodes;
}

//create the component ptr from a string
std::unique_ptr<Component> createComp(const std::string& data) {
	//create a string stream and declarwe a name var
	std::istringstream iss(data);
	std::string name;
	//if a name cannot be found from the stream return nullptr
	if (!(iss >> name)) {
		return nullptr;
	}

	//get the initila char of the string
	char initialC = (char)tolower(name[0]);

	//if the first char is a * (comment) return nullptr
	if (initialC == '*') {
		return nullptr;
	}

	//if the name/line starts with .tram
	if (name == ".tran") {
		//set the timeIncrement andf timeStop, if they cant be retrived
		//throw an error
		if (!(iss >> timeIncrement >> timeStop)) {
			throw std::invalid_argument("Invalid time formatting" + data);
		}
		//declare a string flag for UIC
		std::string uicFlag;
		//if uic can be retrived and it equals UIC, set UIC equal to true
		//and return nullptr
		if (iss >> uicFlag && uicFlag == "uic") {
			UIC = true;
		}
		return nullptr;
	}
	//get a value (resistance, capacitance, etc.) and nodes
	double value;
	std::string node1, node2;
	//if they arent found/avalaible, throw an error
	if (!(iss >> node1 >> node2 >> value)) {
		throw std::invalid_argument("Invalid component formatting" + data);
	}

	//if the initial char is 'r', create andf return a new Resistor pointer
	if (initialC == 'r') {
		return std::make_unique<Resistor>(name, node1, node2, value);
	}
	//if the initial char is 'i', create andf return a new CurrentSource pointer
	else if (initialC == 'i') {
		return std::make_unique<CurrentSource>(name, node1, node2, value);
	}
	//if the initial char is 'v', create andf return a new VoltageSource pointer
	else if (initialC == 'v') {
		return std::make_unique<VoltageSource>(name, node1, node2, value);
	}
	//if the initial char is 'r', create andf return a new Capacitor pointer
	else if (initialC == 'c') {
		auto capacitor = std::make_unique<Capacitor>(name, node1, node2, value);
		//if there is an itial voltage, add it bfore returning
		double initialVoltage;
		if (iss >> initialVoltage) {
			capacitor->setPrevVolt(initialVoltage);
		}
		return capacitor;
	}
	//if the initial char is 'r', create andf return a new resistor pointer
	else if (initialC == 'l') {
		auto inductor = std::make_unique<Inductor>(name, node1, node2, value);
		//if there is an initial current add if bfore returning
		double initialCurrent;
		if (iss >> initialCurrent) {
			inductor->setPrevCurrent(initialCurrent);
		}
		return inductor;
	}
	//if it cant be found, throw an error
	else {
		throw std::invalid_argument("Invalid component type" + data);
	}
}

//the main method
int main() {
	try {
		//read from circuit file
		std::ifstream file("examples/circuit.ckt");

		//if the file cant be opened
		if (!file.is_open()) {
			std::cerr << "Error, file not opened" << std::endl;
			return 1;
		}

		//declare component arrya
		std::vector<std::unique_ptr<Component>> comps;

		//decalre strring to parse file lines
		std::string line;

		//while the file has lines
		while (std::getline(file, line)) {
			//add the liens data to the componenet vector
			std::unique_ptr<Component> tempComp = createComp(line);
			//if createComp returns nullptr
			if (tempComp == nullptr) {
				continue;
			}
			//add the component to comps
			comps.push_back(std::move(tempComp));
		}

		//find the nodes in comps and make an unordered map of them
		auto nodes = findNodes(comps);

		//if UIC is off
		if (!UIC) {
			//start from a DC state
			//create MNA matrix
			System dcSystem = constructMatrix(comps, nodes, true);
			//solve the system
			std::vector<double> x = solve(dcSystem);
			std::cout << "t=0.0";
			//outpur the voltage at node
			for (const auto& [node, index] : nodes) {
				std::cout << " | V(" << node << ")=" << x[index];
			}
			std::cout << '\n';
			//update caps and inductors
			updateCapacitors(comps, nodes, x);
			updateInductors(comps, nodes, x);
		}

		//loop that goes until timeStop
		for (double t = timeIncrement; t <= timeStop + 1e-12; t += timeIncrement) {
			//create MNA Matrix
			System system = constructMatrix(comps, nodes);
			//solve the system
			std::vector<double> x = solve(system);
			std::cout << "t=" << t;
			//output the valotalge at each node
			for (const auto& [node, index] : nodes) {
				std::cout << " | V(" << node << ")=" << x[index];
			}
			std::cout << '\n';
			//update caps and inductors
			updateCapacitors(comps, nodes, x);
			updateInductors(comps, nodes, x);
		}
	}
	catch (const std::exception& e) {
		std::cerr << "Simulation Error: " << e.what() << '\n';
		return 1;
	}
	//return 0
	return 0;
}