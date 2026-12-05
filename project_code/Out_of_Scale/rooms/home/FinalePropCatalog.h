#pragma once

#include "HomeFinale.h"
#include "FinaleBedroomProps.h"
#include "FinaleMilitaryProps.h"
#include "FinaleTeamProps.h"

#include <variant>

namespace home_finale::catalog {
using Team = home_team_props::Model;
using Bedroom = finale_bedroom::Model;
struct Notebook {};
using Model = std::variant<Team, MilitaryModel, Bedroom, Notebook>;
enum class Bookmark { None, Envelope, Badge, Together };

struct Entry {
    Region region;
    Model model;
    glm::vec2 floorPosition;
    SupportShape support = SupportShape::Block;
    Bookmark bookmark = Bookmark::None;

    constexpr glm::vec3 modelSize() const {
        if (const auto* team = std::get_if<Team>(&model)) return home_team_props::size(*team);
        if (const auto* military = std::get_if<MilitaryModel>(&model)) return militaryModelSize(*military);
        if (const auto* bedroom = std::get_if<Bedroom>(&model)) return finale_bedroom::size(*bedroom);
        return {1.11f, .36f, .89f};
    }

    // The loose book sits on top of its carrier; the bedroom book fits inside its shelf.
    constexpr float bookThickness() const {
        return bookmark == Bookmark::Envelope || bookmark == Bookmark::Badge ? .045f : 0.f;
    }
};

inline constexpr std::array entries{
    Entry{Region::School, Team::SchoolDesk, {-7.90f, 12.80f}},
    Entry{Region::School, Team::SchoolChair, {-7.40f, 15.80f}, SupportShape::SchoolChair},
    Entry{Region::School, Notebook{}, {-7.95f, 18.45f}},
    Entry{Region::School, Team::SchoolLectern, {-5.80f, 16.60f}},
    Entry{Region::School, Team::SchoolDesk, {-5.70f, 18.10f}},
    Entry{Region::Military, MilitaryModel::Locker, {-6.35f, 28.90f}},
    Entry{Region::Military, MilitaryModel::Television, {-3.80f, 29.10f}},
    Entry{Region::Military, MilitaryModel::Bedding, {-1.35f, 27.65f}, SupportShape::Block, Bookmark::Envelope},
    Entry{Region::Military, MilitaryModel::Bed, {-6.40f, 32.20f}, SupportShape::Bed},
    Entry{Region::Military, MilitaryModel::Pack, {-4.10f, 31.75f}},
    Entry{Region::Office, Team::OfficeCabinet, {15.40f, 26.95f}, SupportShape::Block, Bookmark::Badge},
    Entry{Region::Office, Team::OfficeFiles, {13.30f, 25.50f}},
    Entry{Region::Office, Team::OfficePrinter, {15.10f, 24.70f}},
    Entry{Region::Office, Team::OfficeDesk, {15.40f, 29.80f}},
    Entry{Region::Office, Team::OfficeChair, {14.90f, 32.40f}, SupportShape::OfficeChair},
    Entry{Region::Home, Bedroom::Shelf, {6.85f, 11.45f}, SupportShape::Block, Bookmark::Together},
    Entry{Region::Home, Bedroom::Cushion, {9.10f, 10.15f}},
    Entry{Region::Home, Bedroom::Nightstand, {11.45f, 11.45f}},
    Entry{Region::Home, Bedroom::Tower, {13.85f, 10.25f}},
    Entry{Region::Home, Bedroom::Desk, {8.60f, 15.20f}},
};
static_assert(entries.size() == puzzlePropCount);
} // namespace home_finale::catalog
