#include "stack.h"
#include <algorithm>
#include <utility>

using namespace std;

Stack::Stack(int n) : pitems(new Item[n]), size(n), top(-1){}

Stack::Stack(const Stack &st) : pitems(new Item[st.size]), size(st.size), top(st.top){
    copy_n(st.pitems, top + 1, pitems);
}

Stack::~Stack(){
    delete[] pitems;
}

bool Stack::isempty() const{
    return top == -1;
}

bool Stack::isfull() const{
    return top + 1 == size;
}

bool Stack::push(const Item &item){
    if (isfull()){
        return false;
    }
    pitems[++top] = item;
    return true;
}

bool Stack::pop(Item &item){
    if (isempty()){
        return false;
    }
    item = pitems[top--];
    return true;
}

Stack &Stack::operator=(const Stack &st){
    if (this != &st){
        Stack temp(st);
        swap(pitems, temp.pitems);
        swap(size, temp.size);
        swap(top, temp.top);
    }
    return *this;
}
