#include "TestSupport.hpp"
#include "physics/Constants.hpp"
#include "physics/Hohmann.hpp"
#include "physics/Integrator.hpp"
#include "physics/CircularOrbit.hpp"
#include "physics/OrbitalElements.hpp"
#include "physics/PlanetPresets.hpp"
#include <limits>

using namespace physics;
using namespace physics::constants;
using test::check;
using test::checkNear;

int main() {
    test::Suite suite;
    suite.run("Vector operations", [] {
        const Vector2 a{3,4}, b{-2,5};
        checkNear(a.norm(), 5, 1e-14, "Norm");
        checkNear(a.dot(b), 14, 1e-14, "Dot product");
        checkNear(a.cross(b), 23, 1e-14, "Cross product");
        checkNear((a+b).x, 1, 1e-14, "Vector addition");
        checkNear((a-b).y, -1, 1e-14, "Vector subtraction");
        checkNear((a*2/4).y, 2, 1e-14, "Scalar operations");
    });
    suite.run("Inverse-square gravity and velocities", [] {
        const auto g = gravitationalAcceleration({3,4}, 25);
        checkNear(g.x, -0.6, 1e-14, "Gravity x");
        checkNear(g.y, -0.8, 1e-14, "Gravity y");
        checkNear(gravitationalAcceleration({6,8},25).norm(), .25, 1e-14, "Inverse square");
        checkNear(circularVelocity(5,25), std::sqrt(5.0), 1e-14, "Circular speed");
        checkNear(escapeVelocity(5,25), std::sqrt(10.0), 1e-14, "Escape speed");
        test::checkThrows<std::domain_error>([]{ gravitationalAcceleration({},1); }, "Zero radius");
    });
    suite.run("Analytical circular motion", [] {
        const auto s = circularOrbitState(1,1,0,PI/2);
        checkNear(s.position.x,0,1e-14,"Quarter orbit x");
        checkNear(s.position.y,1,1e-14,"Quarter orbit y");
        checkNear(s.velocity.x,-1,1e-14,"Quarter orbit vx");
        checkNear(s.velocity.y,0,1e-14,"Quarter orbit vy");
        checkNear(specificEnergy(s,1),-.5,1e-14,"Specific energy");
        checkNear(specificAngularMomentum(s),1,1e-14,"Specific angular momentum");
    });
    suite.run("Earth-Mars reference values", [] {
        const auto s = calculateHohmann(AU,1.524*AU,MU_SUN);
        checkNear(s.semiMajorAxis/AU,1.262,1e-12,"Semi-major axis");
        checkNear(s.eccentricity, .524/2.524,1e-12,"Eccentricity");
        checkNear(s.transferTime/DAY,258.915150233568,1e-8,"Transfer time (days)");
        checkNear(s.deltaV1/KM,2.9461,1e-4,"Departure delta-v (km/s)");
        checkNear(s.deltaV2/KM,2.6500,1e-4,"Arrival delta-v (km/s)");
        checkNear(s.phaseAngle*RAD_TO_DEG,44.3612,1e-3,"Phase angle (degrees)");
    });
    suite.run("All 56 ordered analytical transfers", [] {
        int count = 0;
        for (const auto& p : planets) for (const auto& q : planets) {
            const double r = p.orbitalRadius, R = q.orbitalRadius;
            if (r == R) continue;
            const auto s = calculateHohmann(r,R,MU_SUN);
            const auto reverse = calculateHohmann(R,r,MU_SUN);
            const std::string label = std::string(p.name)+" -> "+q.name;
            check(s.eccentricity >= 0 && s.eccentricity < 1,label+" elliptical");
            check((R>r ? s.deltaV1>0 && s.deltaV2>0 : s.deltaV1<0 && s.deltaV2<0),label+" burn signs");
            checkNear(s.totalDeltaV,reverse.totalDeltaV,1e-8,label+" reverse cost");
            checkNear(s.transferTime/reverse.transferTime,1,1e-12,label+" reverse time");
            checkNear(s.deltaV1,-reverse.deltaV2,1e-8,label+" reverse burn");
            checkNear(r*s.transferVelocity1/(R*s.transferVelocity2),1,1e-12,label+" angular momentum");
            const auto target = circularOrbitPosition(R,MU_SUN,s.phaseAngle,s.transferTime);
            checkNear(target.x/R,-1,1e-12,label+" arrival x");
            checkNear(target.y/R,0,1e-12,label+" arrival y");
            ++count;
        }
        check(count==56,"Planetary pair count");
    });
    suite.run("Circular, elliptic and unbound orbital elements", [] {
        const auto c = calculateOrbitalElements({{1,0},{0,1}},1);
        checkNear(c.eccentricity,0,1e-14,"Circular eccentricity");
        check(c.semiMajorAxis && c.apoapsis && c.period,"Circular elements available");
        checkNear(*c.period,2*PI,1e-13,"Circular period");
        const auto e = calculateOrbitalElements({{1,0},{0,std::sqrt(1.5)}},1);
        check(e.semiMajorAxis && e.apoapsis && e.period,"Elliptic elements available");
        checkNear(e.eccentricity,.5,1e-14,"Elliptic eccentricity");
        checkNear(*e.semiMajorAxis,2,1e-13,"Elliptic semi-major axis");
        checkNear(e.periapsis,1,1e-13,"Periapsis");
        checkNear(*e.apoapsis,3,1e-13,"Apoapsis");
        const auto p = calculateOrbitalElements({{1,0},{0,std::sqrt(2.0)}},1);
        checkNear(p.eccentricity,1,1e-14,"Parabolic eccentricity");
        check(!p.semiMajorAxis && !p.apoapsis && !p.period,"Parabolic optional elements");
        const auto h = calculateOrbitalElements({{1,0},{0,2}},1);
        checkNear(h.eccentricity,3,1e-14,"Hyperbolic eccentricity");
        check(h.semiMajorAxis && *h.semiMajorAxis<0 && !h.apoapsis && !h.period,"Hyperbolic elements");
        const auto retro = calculateOrbitalElements({{1,0},{0,-1}},1);
        checkNear(retro.specificAngularMomentum,-1,1e-14,"Retrograde momentum");
    });
    suite.run("RK4 fourth-order global convergence", [] {
        const auto exact = circularOrbitState(1,1,0,1);
        auto error = [&](int steps) {
            OrbitalState s{{1,0},{0,1}};
            for(int i=0;i<steps;++i) s=rk4Step(s,1.0/steps,1);
            return (s.position-exact.position).norm();
        };
        const double coarse=error(10), fine=error(20), finer=error(40);
        check(coarse>fine && fine>finer && finer>0,"Errors decrease under step halving");
        checkNear(std::log2(coarse/fine),4,.25,"First observed order");
        checkNear(std::log2(fine/finer),4,.25,"Second observed order");
    });
    suite.run("Invalid analytical inputs", [] {
        for(double bad : {0.0,-1.0,std::numeric_limits<double>::infinity(),std::numeric_limits<double>::quiet_NaN()}) {
            test::checkThrows<std::invalid_argument>([&]{calculateHohmann(bad,2,1);},"Invalid departure radius");
            test::checkThrows<std::invalid_argument>([&]{calculateHohmann(1,bad,1);},"Invalid destination radius");
            test::checkThrows<std::invalid_argument>([&]{calculateHohmann(1,2,bad);},"Invalid mu");
        }
        test::checkThrows<std::domain_error>([]{calculateOrbitalElements({{1,0},{1,0}},1);},"Radial orbit");
        test::checkThrows<std::invalid_argument>([]{calculateOrbitalElements({{0,0},{0,1}},1);},"Zero position");
    });
    return suite.finish();
}
