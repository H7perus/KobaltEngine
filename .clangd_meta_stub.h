// Only for clangd, see .clangd. Never part of the real build.
// clang has no reflection, so this gives it just enough of std::meta to resolve the names.
// Nothing here does anything: add a line when you use a std::meta function that isn't listed.
#pragma once
#if defined(__clang__) && defined(__cplusplus)
namespace std::meta
{
struct info { constexpr bool operator==(const info&) const = default; };
struct access_context { static consteval access_context unchecked() { return {}; } };
template <class T> struct stub_list
{
    constexpr const T* begin() const { return nullptr; }
    constexpr const T* end() const { return nullptr; }
    constexpr decltype(sizeof(0)) size() const { return 0; }
    constexpr bool empty() const { return true; }
    constexpr const T& operator[](decltype(sizeof(0))) const { return *begin(); }
};
struct data_member_options { const char* name = nullptr; };

consteval bool is_bit_field(info) { return {}; }
consteval bool is_type(info) { return {}; }
consteval bool is_type_alias(info) { return {}; }
consteval bool is_class_type(info) { return {}; }
consteval bool is_enum_type(info) { return {}; }
consteval bool is_integral_type(info) { return {}; }
consteval bool is_reference_type(info) { return {}; }
consteval bool is_complete_type(info) { return {}; }
consteval bool is_base_of_type(info, info) { return {}; }
consteval bool has_identifier(info) { return {}; }
consteval const char* identifier_of(info) { return ""; }
consteval info type_of(info) { return {}; }
consteval info dealias(info) { return {}; }
consteval info remove_const(info) { return {}; }
consteval info data_member_spec(info, data_member_options) { return {}; }
consteval info define_aggregate(info, const auto&) { return {}; }
consteval stub_list<info> members_of(info, access_context) { return {}; }
consteval stub_list<info> nonstatic_data_members_of(info, access_context) { return {}; }
consteval stub_list<info> bases_of(info, access_context) { return {}; }
consteval stub_list<info> annotations_of_with_type(info, info) { return {}; }
}
namespace std
{
consteval meta::stub_list<meta::info> define_static_array(const auto&) { return {}; }
consteval const char* define_static_string(const auto&) { return ""; }
}
#endif
