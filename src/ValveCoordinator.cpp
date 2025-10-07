#include <ValveCoordinator.h>
#include <SolenoidControl.h>

// Copyright (c) 2025 Saksham Madan
//
// This file is part of a proprietary project. Unauthorized copying or distribution is prohibited.


ValveCoordinator::ValveCoordinator(SolenoidControl& drain, SolenoidControl& inletA, 
    SolenoidControl& inletB, SolenoidControl& inletC,
    double threshold1, double threshold2, double threshold3)
    : valve1_(drain), valve2_(inletA), valve3_(inletB), valve4_(inletC),
      threshold1_(threshold1), threshold2_(threshold2), threshold3_(threshold3) {
}

ValveCoordinator::~ValveCoordinator() = default;

void ValveCoordinator::logic(int meter, double totalVolume) {
    // Implement the logic for the valve coordination based on the meter and totalVolume
    double v1_vol {0.0}, v2_vol {0.0}, v3_vol {0.0};
    if(meter == 0) v1_vol = totalVolume;
    if(meter == 1) v2_vol = totalVolume;
    if(meter == 2) v3_vol = totalVolume;
    check(v1_vol, v2_vol, v3_vol);
}

void ValveCoordinator::check(double v1_vol, double v2_vol, double v3_vol) {
    // Implement any periodic checks or updates needed for the valves
    bool check1 = (v1_vol >= threshold1_);
    bool check2 = (v2_vol >= threshold2_);
    bool check3 = (v3_vol >= threshold3_);

    if(check1 && check2 && check3) {
        valve1_.open();
        valve2_.close();
        valve3_.close();
        valve4_.close();
    }
    else {
        if(v1_vol < threshold1_) valve2_.open();
        else valve2_.close();
        if(v2_vol < threshold2_) valve3_.open();
        else valve3_.close();
        if(v3_vol < threshold3_) valve4_.open();
        else valve4_.close();

        valve1_.close();
    }
}

