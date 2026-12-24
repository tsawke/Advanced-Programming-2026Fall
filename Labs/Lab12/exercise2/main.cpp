#include <cstdio>
#include <memory>
#include <string>

using namespace std;

int main(){
    double *p_reg = new double(5);
    shared_ptr<double> pd;
    pd.reset(p_reg);
    printf("*pd = %g\n", *pd);

    shared_ptr<double> pshared = pd;
    printf("*pshared = %g\n", *pshared);

    shared_ptr<string> pstr = make_shared<string>("Hello World!");
    printf("*pstr = %s\n", pstr->c_str());
    return 0;
}
