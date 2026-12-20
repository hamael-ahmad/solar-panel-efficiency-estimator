#include "advanced_engine.h"
#include "weather_data.h"
#include <iostream>
#include <iomanip>
#include <cmath>
#include <stdexcept>

static void near(double actual,double expected,double tol=1e-7){
    if(std::abs(actual-expected)>tol*std::max(1.0,std::abs(expected)))throw std::runtime_error("Advanced numerical assertion failed.");
}
int main(int argc,char** argv){
    try{
        // Independently hand-calculated constant-position examples.
        near(constantPositionPOA(800,150,35,180,0,7),800);
        near(constantPositionPOA(800,150,35,180,0,0),800);
        near(constantPositionPOA(800,150,35,180,30,0),941.15,1e-5);
        near(constantPositionPOA(800,150,35,180,30,3),713.59,1e-5);
        near(constantPositionPOA(800,150,35,180,30,7),486.02,1e-5);
        near(constantPositionPOA(200,200,35,180,60,0),200*.75+200*.2*.25);
        near(estimateValue(1000,50).annualCO2Kg,278);
        if(argc<2)throw std::runtime_error("Provide hourly CSV paths.");
        std::cout<<std::setprecision(17);
        for(int arg=1;arg<argc;arg++){
            auto trace=loadHourlyTrace(argv[arg]);
            for(double tilt:{0.,15.,34.,60.,90.})for(int dir=0;dir<8;dir++){
                PanelConfig c;c.panelWatts=550;c.panelCount=10;c.tilt=tilt;c.orientationIndex=dir;c.performanceRatio=.85;
                auto advanced=calculateAdvanced(c,trace);Result standard;
                calculateResult(standard,c,trace.pairedStandard);
                if(tilt==0) near(advanced.annualPOA,weightedPeakSunHours(trace.pairedStandard)*daysInYear(trace.pairedStandard));
                const auto value=estimateValue(advanced.energy.annualKWh,50);
                std::cout<<trace.pairedStandard.name<<','<<tilt<<','<<ORIENTATION_NAMES[dir]<<','<<standard.annualKWh<<','<<advanced.energy.annualKWh<<','<<value.annualPKR<<','<<value.annualCO2Kg;
                for(int m=0;m<12;m++)std::cout<<','<<standard.monthlyKWh[m]<<','<<advanced.energy.monthlyKWh[m];
                std::cout<<'\n';
            }
            PanelConfig z;z.panelWatts=550;z.panelCount=10;z.tilt=34;z.orientationIndex=0;z.performanceRatio=0;
            near(calculateAdvanced(z,trace).energy.annualKWh,0);
            const auto optimum=optimizeAdvanced(z,trace);
            std::cout<<"OPT,"<<trace.pairedStandard.name<<','<<optimum.energy.config.tilt<<','<<ORIENTATION_NAMES[optimum.energy.config.orientationIndex]<<','<<optimum.annualPOA<<'\n';
        }
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
