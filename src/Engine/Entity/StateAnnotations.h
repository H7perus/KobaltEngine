#pragma once


namespace KE::Entity
{
    //Attribute for types that are not state.
struct NotState
{
};

//Attribute type for non-interpolated variables (will just pick latest)
struct Flat
{};

}