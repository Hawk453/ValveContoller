#pragma once

class SolenoidControl;

class ValveCoordinator {
public:
    ValveCoordinator(SolenoidControl& drain, SolenoidControl& inletA, 
        SolenoidControl& inletB, SolenoidControl& inletC,
        double threshold1, double threshold2, double threshold3);
    ~ValveCoordinator();
    void logic(int meter, double totalVolume);

private:
    void check(double v1_vol, double v2_vol, double v3_vol);

    SolenoidControl& valve1_;
    SolenoidControl& valve2_;
    SolenoidControl& valve3_;
    SolenoidControl& valve4_;
    double threshold1_;
    double threshold2_;
    double threshold3_;

};