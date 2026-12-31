#pragma once
#include "categories.h"
set<int> expanded;
int defaultsGroup=0;
Order order=defaultOrder();
vector<int> steps;

Profile original;
void beginBuilder(){
  original=draft;
  expanded.clear();
  steps=stepsFor(order,draft,preferences().wall);
  page=Basics;
}
