#pragma once
#include "Definitions.h"
#include "Measurements.h"
#include "../Quartermaster/IndividualHistory.h"
#include "../Quartermaster/MaterialMoisture.h"

namespace Keystone
{
namespace QM = Quartermaster;
enum class Grade { Unknown, Model, MillSurveyed };
struct Shape
{
    // Dry reference dimensions, absolute chord sag and per-axis measurement bound.
    Microns Length=0, Width=0, Depth=0, Bend=0, Error=0;
    bool operator==(const Shape&) const = default;
};
struct Mass
{
    Key DryMg=0, WaterMg=0, MoisturePpm=0;
    Key TotalMg() const { return DryMg+WaterMg; }
    double Kilograms() const { return static_cast<double>(TotalMg()) / 1e6; }
    bool operator==(const Mass&) const = default;
};

struct Specimen
{
    Key World=0, ParentTree=0, Source=0, Item=0, Revision=0;
    Legacy Binding{};
    Pin Material{};
    Grade Class{};
    Shape Dimensions{};
    Mass Weight{};
    bool operator==(const Specimen&) const = default;
};

// Moisture is water/dry, not percentage of carried mass. Use the existing
// authority's measured state. A fractional mg needs a finer contract.
inline std::optional<Mass> Weigh(const QM::MoistureState& state)
{
    if (!QM::ValidMoisture(state)) return {};
    const auto dry=static_cast<Key>(state.DryGrams)*1000;
    const auto numerator=dry*static_cast<Key>(state.Ppm);
    if (numerator%1'000'000) return {};
    return Mass{dry,numerator/1'000'000,static_cast<Key>(state.Ppm)};
}

enum class Check { Ready, UnknownDefinition, WrongMaterial, BadIdentity, BadGeometry,
                   BadMass, InconsistentHistory, WrongParent, Unbalanced, Stale };

inline Check Inspect(const Specimen& s)
{
    const auto def=Resolve(s.Binding);
    if (def.Status!=Resolution::Ready || s.Binding==PracticeTwig) return Check::UnknownDefinition;
    if (!s.World || !s.Source || !s.Item || !s.Revision || s.Source==s.Item)
        return Check::BadIdentity;
    if (s.Material!=(def.Form==Rock ? Stone : Oak)) return Check::WrongMaterial;
    if (s.Class>Grade::MillSurveyed || (def.Form==Rock && s.Class!=Grade::Unknown) ||
        ((def.Form==Twig || def.Form==Tiller) && s.Class==Grade::MillSurveyed)) return Check::WrongMaterial;
    if ((def.Form==Twig || def.Form==Tiller) && (!s.ParentTree || s.ParentTree==s.Item || s.ParentTree==s.Source))
        return Check::BadIdentity;
    const auto& d=s.Dimensions;
    if (d.Length<=0 || d.Length>MaxLength || d.Width<=0 || d.Width>d.Length ||
        d.Depth<=0 || d.Depth>d.Length || d.Bend<0 || d.Bend>d.Length/2 ||
        d.Error<0 || d.Error>=d.Width || d.Error>=d.Depth) return Check::BadGeometry;
    if (!s.Weight.DryMg || s.Weight.DryMg>1'000'000'000'000ull ||
        s.Weight.WaterMg>2*s.Weight.DryMg || s.Weight.MoisturePpm>2'000'000) return Check::BadMass;
    // This profile requires representable integer ppm. Do not substitute
    // inherited ratios for the actual dry and water shares after a cut.
    const auto& m=s.Weight;
    if (m.DryMg*m.MoisturePpm!=m.WaterMg*1'000'000) return Check::BadMass;
    return Check::Ready;
}

// A real history is a projection, never a species, curvature or strength
// source. A fractional gram stays in the observation, never rounded into H.
inline Check CheckInventory(const Specimen& s, const QM::ItemHistory& h)
{
    if (auto status=Inspect(s); status!=Check::Ready) return status;
    if (!QM::ValidItemHistory(h) || h.World!=s.World || h.Item!=s.Item ||
        h.Material!=s.Binding.Code) return Check::InconsistentHistory;
    const auto form=Resolve(s.Binding).Form;
    const auto& f=h.Facts;
    if (h.Kind==QM::HistoryKind::Gathered)
    {
        if (form==Tiller) return Check::WrongParent;
        if (s.Binding==NaturalTwig)
        {
            if (h.NaturalSource!=s.ParentTree || h.Context!=s.Source) return Check::WrongParent;
        }
        else if (h.NaturalSource!=s.Source) return Check::WrongParent;
    }
    const auto& m=s.Weight;
    if (((f.Known&QM::KnownMass) && f.MassGrams*1000!=m.TotalMg()) ||
        ((f.Known&QM::KnownLength) && f.LengthMm*1000!=static_cast<Key>(s.Dimensions.Length)) ||
        ((f.Known&QM::KnownMoisture) && f.MoisturePpm!=m.MoisturePpm))
        return Check::InconsistentHistory;
    return Check::Ready;
}

// A mating envelope, not a structural grade, support decision or permission.
// Sawn stock includes offcuts. Both section axes and bearing length must fit.
struct Joint
{
    Legacy Required;
    Grade Class;
    Shape Nominal;
    Microns LengthTolerance, SectionTolerance, BendTolerance;
};
inline constexpr Joint MillJoint{MillStock,Grade::MillSurveyed,
    {3'240'000,80'000,80'000,0,0},1'000,500,1'000};
inline constexpr Joint ModelJoint{ModelTiller,Grade::Model,
    {160'000,12'000,12'000,6'000,0},500,100,500};

inline Fit CheckFit(const Specimen& s, Key expectedRevision, const Joint& joint)
{
    if (!expectedRevision || s.Revision!=expectedRevision) return Fit::Stale;
    if (s.Material!=Oak) return Fit::WrongSpecies;
    if (s.Binding!=joint.Required) return Fit::WrongForm;
    if (s.Class!=joint.Class || joint.Class==Grade::Unknown || joint.Class>Grade::MillSurveyed)
        return Fit::WrongGrade;
    if (Inspect(s)!=Check::Ready) return Fit::Invalid;
    if (joint.Required==MillStock && s.Weight.MoisturePpm>250'000) return Fit::Wet;
    const auto& d=s.Dimensions;
    const auto& n=joint.Nominal;
    const std::array axes{Compare(d.Length,d.Error,n.Length,joint.LengthTolerance),
        Compare(d.Width,d.Error,n.Width,joint.SectionTolerance),
        Compare(d.Depth,d.Error,n.Depth,joint.SectionTolerance)};
    Fit result=Fit::Within;
    for (auto axis : axes)
    {
        if (axis==Fit::Invalid || axis==Fit::Outside) return axis;
        if (axis==Fit::Measure) result=axis;
    }
    if (n.Bend<0 || n.Bend>MaxLength || joint.BendTolerance<0 || joint.BendTolerance>MaxLength)
        return Fit::Invalid;
    const auto bow=std::abs(d.Bend-n.Bend);
    if (bow>joint.BendTolerance+d.Error) return Fit::Outside;
    if (bow+d.Error>joint.BendTolerance) return Fit::Measure;
    return result;
}
}
