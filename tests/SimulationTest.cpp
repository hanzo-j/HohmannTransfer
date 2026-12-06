#include "TestSupport.hpp"
#include "simulation/Simulation.hpp"
#include <limits>
#include <cstddef>

using namespace physics::constants;
using namespace simulation;
using test::check;
using test::checkNear;

namespace {
    std::size_t finish(Simulation& sim, std::size_t limit=100000) {
        std::size_t steps=0;
        while(!sim.isFinished()) {
            check(steps<limit,"Simulation exceeded test step guard");
            const double old=sim.getElapsedTime();
            check(sim.step(),"Step accepted");
            check(sim.getElapsedTime()>old,"Monotonic time");
            ++steps;
        }
        const double finalTime=sim.getElapsedTime();
        check(!sim.step(),"Finished simulation rejects another step");
        check(sim.getElapsedTime()==finalTime,"Finished state time unchanged");
        return steps;
    }
}

int main() {
    test::Suite suite;
    suite.run("Initial ideal and perturbed mission state", [] {
        SimulationConfig c;
        Simulation ideal(c);
        const auto s=ideal.getSolution();
        checkNear(ideal.getSpacecraft().position.x,c.r1,0,"Initial radius");
        checkNear(ideal.getSpacecraft().velocity.y,s.transferVelocity1,1e-9,"Ideal departure speed");
        checkNear(ideal.getMetrics().elapsedTime,0,0,"Initial metrics time");
        checkNear(ideal.getMetrics().minimumDistance,ideal.getMetrics().distanceToTarget,0,"Initial minimum");
        c.parameters={.9,30*DEG_TO_RAD,12*DEG_TO_RAD};
        Simulation perturbed(c);
        checkNear(perturbed.getSpacecraft().velocity.x,.9*s.deltaV1*.5,1e-9,"Radial burn");
        checkNear(perturbed.getSpacecraft().velocity.y,s.circularVelocity1+.9*s.deltaV1*std::sqrt(3.0)/2,1e-9,"Tangential burn");
        const auto target=perturbed.getTarget().position;
        checkNear(std::remainder(std::atan2(target.y,target.x)-s.phaseAngle,2*PI),12*DEG_TO_RAD,1e-12,"Phase offset");
    });
    suite.run("Nominal arrival and conservation in both directions", [] {
        for(bool inward : {false,true}) {
            SimulationConfig c;
            if(inward) std::swap(c.r1,c.r2);
            Simulation sim(c);
            const auto s=sim.getSolution();
            finish(sim);
            check(sim.getTerminationReason()==TerminationReason::NominalTimeReached,"Nominal termination");
            checkNear(sim.getElapsedTime(),s.transferTime,0,"Exact nominal time");
            check((sim.getSpacecraft().position-physics::Vector2{-c.r2,0}).norm()<10,"Arrival position within 10 m");
            check((sim.getSpacecraft().velocity-physics::Vector2{0,-s.transferVelocity2}).norm()<1e-5,"Arrival velocity within 10 micrometres/s");
            const auto& m=sim.getMetrics();
            check(m.distanceToTarget<10,"Nominal separation within 10 m");
            checkNear(m.relativeVelocity,std::abs(s.deltaV2),1e-5,"Arrival speed mismatch");
            check(m.maxRelativeEnergyError && *m.maxRelativeEnergyError<1e-10,"Energy conservation");
            check(m.maxRelativeMomentumError && *m.maxRelativeMomentumError<1e-10,"Momentum conservation");
            checkNear(m.elapsedTime,s.transferTime,0,"Metric time");
        }
    });
    suite.run("Fixed duration clips the last step", [] {
        SimulationConfig c;
        c.termination.mode=TerminationMode::FixedDuration;
        c.termination.fixedDuration=2*c.timeStep+123.0;
        Simulation sim(c);
        check(finish(sim)==3,"Two full steps plus one partial step");
        checkNear(sim.getElapsedTime(),c.termination.fixedDuration,0,"Exact fixed duration");
        check(sim.getTerminationReason()==TerminationReason::FixedDurationReached,"Fixed duration termination");
    });
    suite.run("Localized underburn encounter", [] {
        SimulationConfig c;
        c.parameters.burnMultiplier=.9;
        c.termination.mode=TerminationMode::ClosestApproach;
        Simulation sim(c);
        double previousTime=0, previousEvent=0;
        std::size_t steps=0;
        while(!sim.isFinished()) {
            check(++steps<100000,"Encounter test step guard");
            previousTime=sim.getElapsedTime();
            previousEvent=encounterEventFunction(sim.getSpacecraft(),sim.getTarget());
            check(sim.step(),"Encounter step accepted");
        }
        check(sim.getTerminationReason()==TerminationReason::ClosestApproachDetected,"Encounter termination");
        check(previousEvent<0,"Closing before encounter");
        check(sim.getElapsedTime()>previousTime && sim.getElapsedTime()-previousTime<c.timeStep,"Localized partial step");
        const auto& m=sim.getMetrics();
        checkNear(m.elapsedTime/DAY,272.863517876385,.0001,"Underburn encounter time (days)");
        checkNear(m.distanceToTarget/KM,22300444.8133474,1.0,"Underburn separation (km)");
        checkNear(m.closestApproachTime,m.elapsedTime,0,"Minimum at localized encounter");
        const auto r=sim.getSpacecraft().position-sim.getTarget().position;
        const auto v=sim.getSpacecraft().velocity-sim.getTarget().velocity;
        checkNear(r.dot(v)/(r.norm()*v.norm()),0,1e-8,"Relative radial velocity vanishes");
        check(!sim.step(),"Encounter termination is final");
    });
    suite.run("Closest-approach search limit", [] {
        SimulationConfig c;
        c.termination.mode=TerminationMode::ClosestApproach;
        c.termination.searchLimit=123.0;
        Simulation sim(c);
        check(finish(sim)==1,"Search limit clips first step");
        check(sim.getTerminationReason()==TerminationReason::SearchLimitReached,"Search limit termination");
        checkNear(sim.getElapsedTime(),123,0,"Search time");
        check(closestApproachDetected(-1,0),"Negative to zero crossing");
        check(!closestApproachDetected(1,-1),"Maximum is not a minimum");
    });
    suite.run("Free propagation", [] {
        SimulationConfig c;
        c.termination.mode=TerminationMode::FreePropagation;
        Simulation sim(c);
        check(!sim.getTimeLimit(),"Free mode has no time limit");
        for(int i=0;i<10;++i) check(sim.step(),"Free step");
        check(!sim.isFinished(),"Free mode remains active");
        checkNear(sim.getElapsedTime(),10*c.timeStep,0,"Free elapsed time");
    });
    suite.run("Metrics track minima and undefined relative invariants", [] {
        const physics::OrbitalState initial{{1,0},{0,1}};
        MetricsTracker tracker(initial,{{3,0},{0,1}},1);
        tracker.update(initial,{{2,0},{0,2}},1);
        tracker.update(initial,{{4,0},{0,4}},2);
        const auto m=tracker.getMetrics();
        checkNear(m.minimumDistance,1,0,"Recorded minimum");
        checkNear(m.closestApproachTime,1,0,"Time of minimum");
        checkNear(m.closestApproachVelocity,1,0,"Velocity at minimum");
        checkNear(m.distanceToTarget,3,0,"Current separation");
        MetricsTracker escape({{1,0},{0,std::sqrt(2.0)}},initial,1);
        check(!escape.getMetrics().maxRelativeEnergyError,"Zero-energy relative error undefined");
        MetricsTracker radial({{1,0},{1,0}},initial,1);
        check(!radial.getMetrics().maxRelativeMomentumError,"Zero-momentum relative error undefined");
    });
    suite.run("Invalid simulation configurations", [] {
        for(double bad : {0.0,-1.0,std::numeric_limits<double>::quiet_NaN(),std::numeric_limits<double>::infinity()}) {
            SimulationConfig c; c.timeStep=bad;
            test::checkThrows<std::invalid_argument>([&]{Simulation s(c);},"Invalid timestep");
        }
        SimulationConfig c; c.parameters.burnMultiplier=-1;
        test::checkThrows<std::invalid_argument>([&]{Simulation s(c);},"Negative burn");
        c={}; c.parameters.burnAngle=std::numeric_limits<double>::quiet_NaN();
        test::checkThrows<std::invalid_argument>([&]{Simulation s(c);},"Nonfinite angle");
        c={}; c.termination.mode=TerminationMode::FixedDuration; c.termination.fixedDuration=0;
        test::checkThrows<std::invalid_argument>([&]{Simulation s(c);},"Invalid fixed duration");
        c={}; c.termination.mode=TerminationMode::ClosestApproach; c.termination.searchLimit=-1;
        test::checkThrows<std::invalid_argument>([&]{Simulation s(c);},"Invalid search limit");
    });
    return suite.finish();
}
