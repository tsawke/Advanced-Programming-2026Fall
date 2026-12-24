#include "shape.h"
#include <cstdio>

using namespace std;

int main(){
    CCube a_cube(4.0, 5.0, 6.0);
    CSphere c_sphere(7.9);

    CStereoShape *p = &a_cube;
    p->Show();

    p = &c_sphere;
    p->Show();

    printf("%d objects are created.\n", CStereoShape::GetNumOfObject());
    return 0;
}
