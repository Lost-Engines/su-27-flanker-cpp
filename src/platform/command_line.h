#pragma once
#include <boost/program_options.hpp>

namespace flanker {

// Apply repeated options and mode switches in the order the caller supplied.
// All tokenisation, arity checks and type conversion use the declarations in cli.
inline void parse_command_line(int argc, char const *const *argv, boost::program_options::options_description const &cli,
    boost::program_options::positional_options_description const &positional = {}) {
  auto const parsed{boost::program_options::command_line_parser(argc, argv).options(cli).positional(positional)
    .style(boost::program_options::command_line_style::allow_long | boost::program_options::command_line_style::long_allow_adjacent
      | boost::program_options::command_line_style::long_allow_next).run()};
  for(auto const &option : parsed.options) {
    boost::program_options::parsed_options occurrence{&cli, parsed.m_options_prefix};
    occurrence.options.push_back(option);
    boost::program_options::variables_map values;
    boost::program_options::store(occurrence, values);
    // Notify only this explicit option, so defaults cannot reset an earlier switch.
    cli.find(option.string_key, false).semantic()->notify(values.at(option.string_key).value());
  }
}

} // namespace flanker
