#include <cmath>
#include <cstdlib>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <matplot/matplot.h>
#include "dlib/matrix.h"

using namespace std;

struct Result {
  int year;
  int circuit;
  int qual;
  double prevPodRate; // previous podium rate at circuit by driver
  double constPoints; // constructor points before race
  bool podium;
};

vector<vector<string>> readCSV(string fileName) {
  vector<vector<string>> data;
  ifstream ifile(fileName);
  if (ifile.fail()) {
    exit(0);
  }

  string line;
  getline(ifile, line); // remove header
  while (getline(ifile, line)) {
    vector<string> values;
    stringstream ss(line);
    string val;
    while (getline(ss, val, ',')) {
      values.push_back(val);
    }
    data.push_back(values);
  }
  return data;
}

dlib::matrix<double> x(const vector<Result>& data, int model) { // input matrix
  int n = data.size();
  int c = 2;
  // add extra columns for upgraded models
  if (model >= 2) {
    c += 100;
  }
  if (model >= 3) {
    c++;
  }
  if (model >= 4) {
    c++;
  }
  dlib::matrix<double> X = dlib::zeros_matrix<double>(n, c);

  for (int i = 0; i < n; ++i) {
    int col = 0;
    X(i, col) = 1; // add intercept
    col++;
    X(i, col) = data[i].qual; // add quali position
    col++;

    // adding extra info to upgraded models
    if (model >= 2) {
      // fill space of race circuit
      X(i, col + data[i].circuit) = 1;
      col += 100;
    }
    if (model >= 3) {
      // add podium rate
      X(i, col) = data[i].prevPodRate;
      col++;
    }
    if (model >= 4) {
      // add constructor points
      X(i, col) = data[i].constPoints;
      col++;
    }
  }
  return X;
}

dlib::matrix<double> y(const vector<Result>& data) { // output matrix
  int n = data.size();
  dlib::matrix<double> Y = dlib::zeros_matrix<double>(n, 1);
  for (int i = 0; i < n; ++i) {
    if (data[i].podium) {
      Y(i, 0) = 1;
    } else {
      Y(i, 0) = 0;
    }
  }
  return Y;
}

int main() {

  // read races data
  vector<int> year(2000, 0);
  vector<int> circuit(2000, 0);
  vector<vector<string>> races = readCSV("f1_data/races.csv");
  for (int i = 0; i < races.size(); ++i) {
    int raceId = stoi(races[i][0]);
    year[raceId] = stoi(races[i][1]);
    circuit[raceId] = stoi(races[i][3]);
  }

  // read qualifying data
  vector<vector<int>> quali(2000, vector<int>(2000, 0));
  vector<vector<string>> qualifying = readCSV("f1_data/qualifying.csv");
  for (int i = 0; i < qualifying.size(); ++i) {
    int raceId = stoi(qualifying[i][1]);
    int driverId = stoi(qualifying[i][2]);
    quali[raceId][driverId] = stoi(qualifying[i][5]);
  }

  // read constructor data
  vector<vector<double>> points(2000, vector<double>(300, 0)); // <300 constructors
  vector<vector<string>> standings = readCSV("f1_data/constructor_standings.csv");
  for (int i = 0; i < standings.size(); ++i) {
    int raceId = stoi(standings[i][1]);
    int constructorId = stoi(standings[i][2]);
    if (constructorId < 300) {
      points[raceId][constructorId] = stod(standings[i][3]);
    }
  }

  // read results data
  vector<vector<int>> starts(2000, vector<int>(100, 0)); // <100 circuits
  vector<vector<int>> podiums(2000, vector<int>(100, 0));
  vector<Result> finishes;

  vector<vector<string>> results = readCSV("f1_data/results.csv");
  for (int i = 0; i < results.size(); ++i) {
    int raceId = stoi(results[i][1]);
    int driverId = stoi(results[i][2]);
    int constructorId = stoi(results[i][3]);
    int finish = stoi(results[i][8]);
    int circuitId = circuit[raceId];

    // finding podium rate by driver by circuit
    if (circuitId >= 100 || constructorId >= 300) continue; // don't include values with ids we are not using
    double rate = 0;
    int numStarts = starts[driverId][circuitId];
    if (numStarts > 0) {
      rate = (double) podiums[driverId][circuitId] / numStarts;
    }

    // finding constructor points after previous race
    double prevPoints = 0;
    if (year[raceId - 1] == year[raceId]) { // making sure it's not the first round
      prevPoints = points[raceId - 1][constructorId]; // -1 since previous race
    }

    // add result to finishes if in a season we are including and doesn't have missing data
    if (year[raceId] >= 2003 && quali[raceId][driverId] > 0) {
      Result r;
      r.year = year[raceId];
      r.circuit = circuitId;
      r.qual = quali[raceId][driverId];
      r.prevPodRate = rate;
      r.constPoints = prevPoints;
      r.podium = finish <= 3;
      finishes.push_back(r);
    }

    // add info to data tables
    starts[driverId][circuitId]++;
    if (finish <= 3) {
      podiums[driverId][circuitId]++;
    }
  }

  // split into train/test data
  vector<Result> train;
  vector<Result> test;
  for (int i = 0; i < finishes.size(); ++i) {
    if (finishes[i].year < 2017) {
      train.push_back(finishes[i]);
    } else {
      test.push_back(finishes[i]);
    }
  }

  // results data for model fitting
  dlib::matrix<double> trainY = y(train);
  dlib::matrix<double> testY = y(test);

  // baseline model (average podium rate)
  double trainMean = 0;
  for (int i = 0; i < train.size(); ++i) {
    if (train[i].podium) {
      trainMean += 1;
    }
  }
  trainMean /= train.size();

  // baseline model testing
  double ste = 0; // squared testing error for baseline
  for (int i = 0; i < test.size(); ++i) {
    double diff = testY(i, 0) - trainMean;
    ste += diff * diff;
  }

  // calculate actual podium rates
  vector<double> qs;
  vector<double> actual;
  vector<double> pred1;
  vector<double> pred4;
  for (int q = 1; q <= 20; ++q) {
    qs.push_back(q);
    double sum = 0;
    int count = 0;
    for (int j = 0; j < test.size(); ++j) {
      if (test[j].qual == q) {
        sum += testY(j, 0);
        count++;
      }
    }
    if (count > 0) {
      actual.push_back(sum / count);
    } else {
      actual.push_back(0);
    }
  }

  vector<double> r2_vals;
  for (int i = 1; i <= 4; ++i) { // testing base model with 3 added layers
    dlib::matrix<double> trainX = x(train, i);
    dlib::matrix<double> testX = x(test, i);

    dlib::matrix<double> w = dlib::pinv(trainX) * trainY; // least squares fit
    dlib::matrix<double> pred = testX * w; // testing prediction

    // get avg prediction of qualifying position
    if (i == 1 || i == 4) { // only for base and final model
      for (int q = 1; q <= 20; ++q) {
        double sum = 0;
        int count = 0;
        for (int j = 0; j < test.size(); ++j) {
          if (test[j].qual == q) {
            sum += pred(j, 0);
            count++;
          }
        }
        double avg = 0;
        if (count > 0) {
          avg = sum / count;
        }
        if (i == 1) {
          pred1.push_back(avg);
        } else {
          pred4.push_back(avg);
        }
      }
    }

    double se = 0; // squared testing error for model
    for (int j = 0; j < test.size(); ++j) {
      double err = testY(j, 0) - pred(j, 0);
      se += err * err;
    }

    // calculating statistics
    double mse = se / test.size();
    double r2 = 1 - se / ste;
    r2_vals.push_back(r2);

    cout << "Model: " << i << endl;
    cout << "MSE: " << mse << endl;
    cout << "R^2: " << r2 << endl;
  }

	setenv("GNUTERM", "dumb", 0);
    
  // graphing r^2 comparisons between models
  matplot::figure(true);
  matplot::figure(true)->size(900, 600);
  matplot::bar(r2_vals);
  matplot::xticks({1, 2, 3, 4});
  matplot::xticklabels({"Qualifying", "+ Circuit", "+ Driver history", "+ Team points"});
  matplot::xlabel("Model");
  matplot::ylabel("Testing R^2");
  matplot::save("r2_models_bargraph.png");

  // graphing actual vs predicted podium probability
  matplot::figure(true);
  matplot::hold(matplot::on);
  matplot::plot(qs, actual, "-o");
  matplot::plot(qs, pred1, "--");
  matplot::plot(qs, pred4, "-x");
  matplot::legend({"Actual", "Qualifying", "Complete"});
  matplot::xlabel("Qualifying position");
  matplot::ylabel("Podium probability");
  matplot::ylim({0, 1});
  matplot::save("actual_vs_pred.png");

	return 0;
}
