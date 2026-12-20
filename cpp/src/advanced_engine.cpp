#include "advanced_engine.h"
#include "weather_data.h"
#include "input.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <numeric>
#include <cctype>

namespace {
constexpr double RAD=PI/180.0, CLOSURE=1.5, MAX_DNI=1600;
const double AZIMUTHS[8]={180,135,225,90,270,45,315,0};
std::vector<std::string> split(const std::string& line) {
    std::stringstream ss(line);std::vector<std::string> fields;std::string field;
    while(std::getline(ss,field,',')) fields.push_back(field);
    return fields;
}
std::string read(std::ifstream& f) {
    std::string line;if(!std::getline(f,line))throw std::runtime_error("Unexpected end of hourly CSV.");
    if(!line.empty()&&line.back()=='\r')line.pop_back();
    return line;
}
double numeric(const std::string& text,double lo,double hi,const std::string& label) {
    double v;if(!parseDouble(text,v)||!std::isfinite(v)||v<lo||v>hi)throw std::runtime_error("Invalid "+label+".");
    return v;
}
SunVector solarVector(int day,int days,double hour,double lat,double lon) {
    const double g=2*PI/days*(day-1+(hour-12)/24);
    const double eq=229.18*(.000075+.001868*std::cos(g)-.032077*std::sin(g)-.014615*std::cos(2*g)-.040849*std::sin(2*g));
    const double delta=.006918-.399912*std::cos(g)+.070257*std::sin(g)-.006758*std::cos(2*g)+.000907*std::sin(2*g)-.002697*std::cos(3*g)+.00148*std::sin(3*g);
    const double raw=(hour*60+eq+4*lon-300)/4-180;
    const double omega=(std::fmod(std::fmod(raw+180,360)+360,360)-180)*RAD,phi=lat*RAD;
    return {-std::cos(delta)*std::sin(omega),
            std::cos(phi)*std::sin(delta)-std::sin(phi)*std::cos(delta)*std::cos(omega),
            std::sin(phi)*std::sin(delta)+std::cos(phi)*std::cos(delta)*std::cos(omega)};
}
SunVector normal(double tilt,int orientation){
    if(!std::isfinite(tilt)||tilt<0||tilt>90||orientation<0||orientation>=8)throw std::runtime_error("Invalid panel geometry.");
    const double b=tilt*RAD,a=AZIMUTHS[orientation]*RAD;
    return {std::sin(b)*std::sin(a),std::sin(b)*std::cos(a),std::cos(b)};
}
double project(double ghi,double dhi,double bhi,const std::vector<SunVector>& v,const SunVector& n,double cz) {
    double ci=0;for(const auto& s:v)ci+=std::max(0.0,s.east*n.east+s.north*n.north+s.up*n.up);
    if(bhi>0&&cz<=0)throw std::runtime_error("Positive beam without sunlit geometry.");
    return (bhi>0?bhi*(ci/12)/cz:0)+dhi*(1+n.up)/2+ghi*SOLAR_ALBEDO*(1-n.up)/2;
}
std::string timestamp(int year,int month,int day,int hour){
    std::ostringstream o;o<<std::setfill('0')<<std::setw(4)<<year<<'-'<<std::setw(2)<<month<<'-'<<std::setw(2)<<day<<'T'<<std::setw(2)<<hour<<":00";
    return o.str();
}
}
HourlyTrace loadHourlyTrace(const std::string& filename){
    std::ifstream f(filename);
    if(!f)throw std::runtime_error("Hourly archive missing: "+filename);
    if(read(f)!="city,year,latitude,longitude,grid_latitude,grid_longitude,utc_offset_seconds,model,retrieved_at,response_sha256")throw std::runtime_error("Unexpected hourly metadata header.");
    auto meta=split(read(f));if(meta.size()!=10||meta[0].empty()||meta[6]!="18000"||meta[7]!="era5"||meta[8].empty()||meta[9].size()!=64||
        !std::all_of(meta[9].begin(),meta[9].end(),[](unsigned char ch){return std::isxdigit(ch);}))throw std::runtime_error("Invalid hourly metadata.");
    HourlyTrace trace;auto& city=trace.pairedStandard;
    city.name=meta[0];city.source="Open-Meteo ERA5, validated local hourly archive";
    int year=0;if(!parseInt(meta[1],year)||year<1900||year>2100)throw std::runtime_error("Invalid year.");
    city.year=year;city.latitude=numeric(meta[2],-90,90,"latitude");trace.longitude=numeric(meta[3],-180,180,"longitude");
    trace.gridLatitude=numeric(meta[4],-90,90,"grid latitude");trace.gridLongitude=numeric(meta[5],-180,180,"grid longitude");
    if(std::abs(city.latitude-trace.gridLatitude)>.75||std::abs(trace.longitude-trace.gridLongitude)>.75)throw std::runtime_error("Grid location mismatch.");
    trace.retrievedAt=meta[8];trace.responseSHA256=meta[9];
    if(read(f)!="end_local,ghi_w_m2,dhi_w_m2,bhi_w_m2,dni_w_m2")throw std::runtime_error("Unexpected hourly units/header.");
    const int totalDays=daysInYear(city);int dayOfYear=0;
    trace.intervals.reserve(totalDays*24);
    for(int m=0;m<12;m++){
        const int days=daysInMonth(city,m);
        for(int d=1;d<=days;d++){
            ++dayOfYear;
            for(int h=0;h<24;h++){
                int y=year,em=m+1,ed=d,eh=h+1;
                if(eh==24){eh=0;ed++;if(ed>days){ed=1;em++;if(em==13){em=1;y++;}}}
                const std::string stamp=timestamp(y,em,ed,eh);
                auto fields=split(read(f));
                if(fields.size()!=5||fields[0]!=stamp)throw std::runtime_error("Unexpected hourly timestamp: expected "+stamp);
                HourlyInterval r;r.month=m;
                r.ghi=numeric(fields[1],0,1600,"GHI at "+stamp);r.dhi=numeric(fields[2],0,1600,"DHI at "+stamp);
                const double beam=numeric(fields[3],0,1600,"BHI at "+stamp);
                r.dni=numeric(fields[4],0,MAX_DNI,"DNI at "+stamp);
                if(r.dhi-r.ghi>CLOSURE||std::abs(r.ghi-r.dhi-beam)>CLOSURE)throw std::runtime_error("Irradiance closure failed at "+stamp);
                if(r.dhi>r.ghi){r.dhi=r.ghi;trace.reconciled++;}
                r.bhi=r.ghi-r.dhi;if(std::abs(r.bhi-beam)>1e-9)trace.reconciled++;
                if(r.bhi>0){
                    for(int j=0;j<12;j++){
                        auto s=solarVector(dayOfYear,totalDays,h+(j+.5)/12,city.latitude,trace.longitude);
                        if(s.up>0){r.sunlit.push_back(s);r.zenithMean+=s.up/12;}
                    }
                    if(r.zenithMean<=1e-10){
                        if(r.bhi<=1&&beam<=1){r.dhi=r.ghi;r.bhi=0;trace.lowLightCorrections++;}
                        else throw std::runtime_error("Positive beam without sunlit geometry at "+stamp);
                    }
                    if(r.bhi>0){
                        const double effective=r.bhi/r.zenithMean;
                        if(effective>MAX_DNI)throw std::runtime_error("Implausible effective DNI at "+stamp);
                        trace.maxEffectiveDNI=std::max(trace.maxEffectiveDNI,effective);
                    }
                }
                trace.maxReportedDNI=std::max(trace.maxReportedDNI,r.dni);
                city.monthlySun[m]+=r.ghi/1000/days;
                trace.intervals.push_back(std::move(r));
            }
        }
    }
    std::string extra;while(std::getline(f,extra))if(!trim(extra).empty())throw std::runtime_error("Excess hourly intervals.");
    return trace;
}
AdvancedResult calculateAdvanced(const PanelConfig& c,const HourlyTrace& trace){
    if(!std::isfinite(c.panelWatts)||c.panelWatts<50||c.panelWatts>1000||c.panelCount<1||c.panelCount>100||
       !std::isfinite(c.performanceRatio)||c.performanceRatio<0||c.performanceRatio>1)throw std::runtime_error("Invalid configuration.");
    const auto n=normal(c.tilt,c.orientationIndex);
    const int days=daysInYear(trace.pairedStandard);
    if(trace.intervals.size()!=static_cast<size_t>(days*24))throw std::runtime_error("Incomplete hourly trace.");
    AdvancedResult r;r.energy.config=c;
    for(const auto& h:trace.intervals)if(h.ghi>0)r.monthlyPOA[h.month]+=project(h.ghi,h.dhi,h.bhi,h.sunlit,n,h.zenithMean)/1000;
    double horizontal=0;
    for(int m=0;m<12;m++){
        r.annualPOA+=r.monthlyPOA[m];r.energy.monthlyKWh[m]=systemSizeKW(c)*r.monthlyPOA[m]*c.performanceRatio;
        r.energy.annualKWh+=r.energy.monthlyKWh[m];horizontal+=trace.pairedStandard.monthlySun[m]*daysInMonth(trace.pairedStandard,m);
    }
    r.energy.dailyKWh=r.energy.annualKWh/days;
    r.energy.relativeYield=horizontal>0?r.annualPOA/horizontal*c.performanceRatio*100:0;
    return r;
}
AdvancedResult optimizeAdvanced(const PanelConfig& config,const HourlyTrace& trace){
    // Search the exact same 0–90 integer candidates and compass directions
    // as the browser. Rank unit POA (independent of capacity and PR).
    AdvancedResult best;double bestPOA=-1;
    const int northClockwise[8]={7,5,3,1,0,2,4,6};
    for(int direction:northClockwise)for(int tilt=0;tilt<=90;tilt++){
        auto c=config;c.orientationIndex=direction;c.tilt=tilt;
        auto candidate=calculateAdvanced(c,trace);
        if(candidate.annualPOA>bestPOA+1e-10){bestPOA=candidate.annualPOA;best=std::move(candidate);}
    }
    return best;
}
ValueEstimate estimateValue(double annual,double tariff){
    if(!std::isfinite(annual)||annual<0||!std::isfinite(tariff)||tariff<0||tariff>10000)throw std::runtime_error("Invalid tariff or energy.");
    return {annual/12*tariff,annual*tariff,annual*SOLAR_CO2_FACTOR};
}
double constantPositionPOA(double ghi,double dhi,double zenith,double azimuth,double tilt,int direction){
    double z=zenith*RAD,a=azimuth*RAD;
    SunVector s{std::sin(z)*std::sin(a),std::sin(z)*std::cos(a),std::cos(z)};
    std::vector<SunVector> v;if(s.up>0)v.assign(12,s);
    return project(ghi,dhi,ghi-dhi,v,normal(tilt,direction),std::max(0.0,s.up));
}
std::string hourlySlug(const std::string& name){
    if(name=="Bagh (AJK)")return "bagh";
    std::string slug;for(unsigned char c:name)slug+=static_cast<char>(std::tolower(c));return slug;
}
