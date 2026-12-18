#include <cmath>
#include <cstdlib>
#include <matplot/matplot.h>

#include "dlib/clustering.h"
#include "dlib/rand.h"

using namespace std;

//Compile and run with dlib and matplot
int main() {
		setenv("GNUTERM", "dumb", 0);
    
    //For matplot you need to use matplot::
		vector<double> x = matplot::linspace(0, 2 * matplot::pi);
    
		//For dlib you need to use dlib::
    typedef dlib::matrix<double,4,1> sample_type;
    
		return 0;
}
