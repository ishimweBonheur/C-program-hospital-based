#include "insurance.h"
double insurance_fraction(int type) {
    return type==1 ? 0.5 : type==2 ? 0.8 : 0.0;
}
