#include <cmath>
#include <cstdlib>
#include <matplot/matplot.h>
#include <string>
#include <fstream>
#include <sstream>

using namespace std;

//Compile and run with dlib and matplot
int main() {

  // get year and circuit of race
  vector<int> year(2000); //place vector size based on id # limit
  vector<int> circuit(2000);

  ifstream racesFL("f1_data/races.csv");
  if (racesFL.fail()) {
    return 1;
  }

  string val;
  int raceId;

  string line;
  getline(racesFL, line); // remove column titles
  while (getline(racesFL, line)) {
    vector<string> r_values;
    stringstream ss(line);
    while (getline(ss, val, ',')) {
      r_values.push_back(val);
    }
    raceId = stoi(r_values[0]);

    year[raceId] = stoi(r_values[1]);
    circuit[raceId] = stoi(r_values[3]);
  }

  // get names of circuits
  vector<string> circuitNames(2000);
  ifstream circuitsFL("f1_data/circuits.csv");
  if (circuitsFL.fail()) {
    return 1;
  }

  getline(circuitsFL, line); // remove column titles
  while (getline(circuitsFL, line)) {
    vector<string> c_values;
    stringstream ss(line);
    while (getline(ss, val, ',')) {
      c_values.push_back(val);
    }
    int circuitId = stoi(c_values[0]);
    circuitNames[circuitId] = c_values[1];
  }

  // get grid position based on race and driver
  vector<vector<int>> quali(2000, vector<int>(2000, 0));
  ifstream qualiFL("f1_data/qualifying.csv");
  if (qualiFL.fail()) {
    return 1;
  }

  getline(qualiFL, line); // remove column titles
  while (getline(qualiFL, line)) {
    vector<string> q_values;
    stringstream ss(line);
    while(getline(ss, val, ',')) {
      q_values.push_back(val);
    }
    raceId = stoi(q_values[1]);
    int driverId = stoi(q_values[2]);

    quali[raceId][driverId] = stoi(q_values[5]);
  }

  // get finishing position based on race and driver
  ifstream resultsFL("f1_data/results.csv");
  if (resultsFL.fail()) {
    return 1;
  }

  vector<int> qualByDriver(2000, 0);
  vector<int> posByDriver(2000, 0);
  vector<int> qualByCircuit(2000, 0);
  vector<int> posByCircuit(2000, 0);
  vector<int> driverCount(2000, 0);
  vector<int> circuitCount(2000, 0);
  vector<int> changeByCircuit(2000, 0);

  getline(resultsFL, line); // remove column titles
  while (getline(resultsFL, line)) {
    vector<string> f_values;
    stringstream ss(line);
    while(getline(ss, val, ',')) {
      f_values.push_back(val);
    }

    raceId = stoi(f_values[1]);
    int driverId = stoi(f_values[2]);
    int pos = stoi(f_values[8]);
    int qual = quali[raceId][driverId];
    int circuitId = circuit[raceId];

    if (qual == 0) continue; // don't include values without qualifying stats
    if (year[raceId] < 2003) continue; // don't include values without reliable qualifying

    changeByCircuit[circuitId] += abs(qual - pos);

    qualByDriver[driverId] += qual;
    posByDriver[driverId] += pos;
    qualByCircuit[circuitId] += qual;
    posByCircuit[circuitId] += pos;
    driverCount[driverId]++;
    circuitCount[circuitId]++;
  }
  

  // get averages
  vector<double> driverQualAvg;
  vector<double> driverPosAvg;
  for (int i = 0; i < 2000; ++i) {
    if (driverCount[i] >= 20) { // limiting to drivers with 20+ races
      driverQualAvg.push_back((double) qualByDriver[i] / driverCount[i]);
      driverPosAvg.push_back((double) posByDriver[i] / driverCount[i]);
    }
  }

  vector<double> circuitQualAvg;
  vector<double> circuitPosAvg;
  vector<double> circuitChangeAvg;
  vector<string> circuitLabels;
  for (int i = 0; i < 2000; ++i) {
    if (circuitCount[i] >= 100) { // limiting to circuits with 100+ finishes
      circuitQualAvg.push_back((double) qualByCircuit[i] / circuitCount[i]);
      circuitPosAvg.push_back((double) posByCircuit[i] / circuitCount[i]);
      circuitChangeAvg.push_back((double) changeByCircuit[i] / circuitCount[i]);
      circuitLabels.push_back(circuitNames[i]);
    }
  }

  // scatterplots

		setenv("GNUTERM", "dumb", 0);
    
    matplot::figure(true);
    matplot::scatter(driverQualAvg, driverPosAvg);
    matplot::xlabel("Average qualifying position");
    matplot::ylabel("Average finishing position");
    matplot::save("avg_pos_drivers.png");

    matplot::figure(true);
    matplot::scatter(circuitQualAvg, circuitPosAvg);
    matplot::xlabel("Average qualifying position");
    matplot::ylabel("Average finishing position");
    matplot::save("avg_pos_circuits.png");

    matplot::figure(true);
    matplot::figure(true)->size(800, 1000);
    matplot::bar(circuitChangeAvg);
    //matplot::gca()->x_axis().ticklabels(circuitLabels);
    matplot::xticks(matplot::iota(1, circuitLabels.size()));
    matplot::xticklabels(circuitLabels);
    matplot::xtickangle(90);
    matplot::xlabel("Circuit");
    matplot::ylabel("Number of positions changed from qualifying to race");
    matplot::save("circuit_pos_change.png");
    
		return 0;
}
