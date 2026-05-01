#pragma once

#include <tuple>
#include <type_traits>

namespace ct::tl {

template <typename... Types>
struct TypeList {};

template <typename Type, typename List>
struct contains_impl {
  static constexpr bool type = false;
};

template <template <typename...> typename List, typename Type, typename... Types>
struct contains_impl<Type, List<Types...>> {
  static constexpr bool type = (std::is_same_v<Type, Types> || ...);
};

template <typename Type, typename List>
constexpr bool contains = contains_impl<Type, List>::type;

template <
    template <typename...> typename List1,
    typename... Types1,
    template <typename...> typename List2,
    typename... Types2>
List1<Types1..., Types2...> operator+(List1<Types1...>, List2<Types2...>);

template <typename... Lists>
struct concat_impl {
  using type = decltype((Lists{} + ...));
};

template <typename... Lists>
using concat = concat_impl<Lists...>::type;

template <typename List>
struct concat_impl<List> {
  using type = List;
};

template <typename Pair>
struct flip_pair;

template <template <typename...> typename Pair, typename First, typename Second>
struct flip_pair<Pair<First, Second>> {
  using type = Pair<Second, First>;
};

template <typename List>
struct flip_all_impl;

template <template <typename...> typename List, typename... Rest>
struct flip_all_impl<List<Rest...>> {
  using type = List<typename flip_pair<Rest>::type...>;
};

template <typename List>
using flip_all = flip_all_impl<List>::type;

template <typename Type, typename... Types>
constexpr std::size_t index_of_unique_helper() {
  std::size_t index = 0;
  for (bool match : {std::is_same_v<Type, Types>...}) {
    if (match) {
      return index;
    }
    ++index;
  }
  return static_cast<std::size_t>(-1);
}

template <typename Type, typename List>
struct index_of_unique_impl;

template <typename Type, template <typename...> typename List, typename... Types>
struct index_of_unique_impl<Type, List<Types...>> {
  static constexpr std::size_t index = index_of_unique_helper<Type, Types...>();
};

template <typename Type, typename List>
constexpr std::size_t index_of_unique = index_of_unique_impl<Type, List>::index;

template <typename Type>
struct flatten_impl {
  using type = TypeList<Type>;
};

template <template <typename...> typename List, typename... Types>
struct flatten_impl<List<Types...>> {
  using type = concat<List<>, typename flatten_impl<Types>::type...>;
};

template <template <typename...> typename List>
struct flatten_impl<List<>> {
  using type = List<>;
};

template <typename List>
using flatten = flatten_impl<List>::type;

template <std::size_t T>
struct T_size_t {
  static constexpr std::size_t value = T;
};

template <typename List, typename Sequence>
struct mapped_list;

template <template <typename...> typename List, typename... Types, std::size_t... Indexes>
struct mapped_list<List<Types...>, std::index_sequence<Indexes...>> {
  using result = List<List<T_size_t<Indexes>, Types>...>;
};

template <typename... Types>
struct helper : Types... {};

template <typename Map, typename Key>
struct get_pair;

template <template <typename...> typename List, typename Key, typename... Pairs>
struct get_pair<List<Pairs...>, Key> {
  template <typename... Rest>
  static List<Key, Rest...> get_pair_function(List<Key, Rest...>*);

  using result = decltype(get_pair_function(static_cast<helper<Pairs...>*>(nullptr)));
};

template <typename Pair>
struct get_second;

template <template <typename...> typename Pair, typename T, typename Key>
struct get_second<Pair<Key, T>> {
  using result = T;
};

template <typename Map, typename Key>
struct get {
  using result = get_second<typename get_pair<Map, Key>::result>::result;
};

template <typename List>
struct get_map;

template <template <typename...> typename List, typename... Types>
struct get_map<List<Types...>> {
  using result = mapped_list<List<Types...>, std::make_index_sequence<sizeof...(Types)>>::result;
};

template <typename T>
struct split_helper;

template <template <typename...> typename List, std::size_t variant, typename... Types, std::size_t... Indexes>
struct split_helper<List<T_size_t<variant>, std::index_sequence<Indexes...>, Types...>> {
  using result =
      List<typename get<typename get_map<List<Types...>>::result, T_size_t<2 * Indexes + variant>>::result...>;
};

template <typename List>
struct split_list;

template <template <typename...> typename List, typename... Types>
struct split_list<List<Types...>> {
  using first = split_helper<List<T_size_t<0>, std::make_index_sequence<(sizeof...(Types) + 1) / 2>, Types...>>::result;
  using second = split_helper<List<T_size_t<1>, std::make_index_sequence<sizeof...(Types) / 2>, Types...>>::result;
};

template <
    typename List1,
    typename List2,
    template <typename Type1, typename Type2> typename Compare,
    typename Sfinae = void>
struct merge;

template <
    template <typename...> typename List1,
    template <typename...> typename List2,
    typename First1,
    typename... Rest1,
    typename First2,
    typename... Rest2,
    template <typename, typename> typename Compare>
struct merge<
    List1<First1, Rest1...>,
    List2<First2, Rest2...>,
    Compare,
    std::enable_if_t<Compare<First1, First2>::value>> {
  using result = concat<List1<First1>, typename merge<List1<Rest1...>, List2<First2, Rest2...>, Compare>::result>;
};

template <
    template <typename...> typename List1,
    template <typename...> typename List2,
    typename First1,
    typename... Rest1,
    typename First2,
    typename... Rest2,
    template <typename, typename> typename Compare>
struct merge<
    List1<First1, Rest1...>,
    List2<First2, Rest2...>,
    Compare,
    std::enable_if_t<!Compare<First1, First2>::value>> {
  using result = concat<List2<First2>, typename merge<List1<First1, Rest1...>, List2<Rest2...>, Compare>::result>;
};

template <
    template <typename...> typename List1,
    template <typename...> typename List2,
    typename First1,
    typename... Rest1,
    template <typename Type1, typename Type2> typename Compare>
struct merge<List1<First1, Rest1...>, List2<>, Compare> {
  using result = List1<First1, Rest1...>;
};

template <
    template <typename...> typename List1,
    template <typename...> typename List2,
    typename First2,
    typename... Rest2,
    template <typename Type1, typename Type2> typename Compare>
struct merge<List1<>, List2<First2, Rest2...>, Compare> {
  using result = List2<First2, Rest2...>;
};

template <typename List, template <typename Type1, typename Type2> typename Compare>
struct merge_sort_impl {};

template <
    template <typename...> typename List,
    template <typename Type1, typename Type2> typename Compare,
    typename... Types>
struct merge_sort_impl<List<Types...>, Compare> {
  using first_list = split_list<List<Types...>>::first;
  using second_list = split_list<List<Types...>>::second;

  using sorted_first = merge_sort_impl<first_list, Compare>::result;
  using sorted_second = merge_sort_impl<second_list, Compare>::result;

  using result = merge<sorted_first, sorted_second, Compare>::result;
};

template <
    template <typename...> typename List,
    template <typename Type1, typename Type2> typename Compare,
    typename Type>
struct merge_sort_impl<List<Type>, Compare> {
  using result = List<Type>;
};

template <template <typename...> typename List, template <typename Type1, typename Type2> typename Compare>
struct merge_sort_impl<List<>, Compare> {
  using result = List<>;
};

template <typename List, template <typename Type1, typename Type2> typename Compare>
using merge_sort = merge_sort_impl<List, Compare>::result;

} // namespace ct::tl
