#include <catch.hpp>

#include <lorina/genlib.hpp>
#include <mockturtle/io/genlib_reader.hpp>

#include <iostream>
#include <sstream>
#include <string>

TEST_CASE( "read genlib file", "[genlib_reader]" )
{
  using mockturtle::phase_type;

  std::vector<mockturtle::gate> gates;

  std::string const file{
      "GATE zero 0 O=CONST0;\n"
      "GATE one 0 O=CONST1;\n"
      "GATE inverter 1 O=!a; PIN * INV 1 999 1.0 1.0 1.0 1.0\n"
      "GATE buffer 2 O=a; PIN * NONINV 1 999 1.0 1.0 1.0 1.0\n"
      "GATE and 5 Y=a*b; PIN * NONINV 1 999 1.0 1.0 1.0 1.0\n"
      "GATE or 5 Y=n1+n2; PIN n1 NONINV 1 999 1.0 1.0 1.0 1.0; PIN n2 NONINV 1 999 0.98 1.0 0.98 1.0\n" };

  std::istringstream in( file );
  auto const result = lorina::read_genlib( in, mockturtle::genlib_reader( gates ) );
  CHECK( result == lorina::return_code::success );

  CHECK( gates.size() == 6u );
  CHECK( gates[0u].id == 0u );
  CHECK( gates[0u].name == "zero" );
  CHECK( gates[0u].expression == "CONST0" );
  CHECK( gates[0u].function._bits[0] == 0 );
  CHECK( gates[0u].num_vars == 0 );
  CHECK( gates[0u].area == 0.0 );
  CHECK( gates[0u].pins.empty() );
  CHECK( gates[0u].output_name == "O" );

  CHECK( gates[1u].id == 1u );
  CHECK( gates[1u].name == "one" );
  CHECK( gates[1u].expression == "CONST1" );
  CHECK( gates[1u].function._bits[0] == 1 );
  CHECK( gates[1u].num_vars == 0 );
  CHECK( gates[1u].area == 0.0 );
  CHECK( gates[1u].pins.empty() );
  CHECK( gates[1u].output_name == "O" );

  CHECK( gates[2u].id == 2u );
  CHECK( gates[2u].name == "inverter" );
  CHECK( gates[2u].expression == "!a" );
  CHECK( gates[2u].function._bits[0] == 1 );
  CHECK( gates[2u].num_vars == 1 );
  CHECK( gates[2u].area == 1.0 );
  CHECK( gates[2u].pins.size() == 1 );
  CHECK( gates[2u].pins[0u].name == "a" );
  CHECK( gates[2u].pins[0u].phase == phase_type::INV );
  CHECK( gates[2u].pins[0u].input_load == 1.0 );
  CHECK( gates[2u].pins[0u].max_load == 999.0 );
  CHECK( gates[2u].pins[0u].rise_block_delay == 1.0 );
  CHECK( gates[2u].pins[0u].rise_fanout_delay == 1.0 );
  CHECK( gates[2u].pins[0u].rise_block_delay == 1.0 );
  CHECK( gates[2u].pins[0u].rise_fanout_delay == 1.0 );
  CHECK( gates[2u].output_name == "O" );

  CHECK( gates[3u].id == 3u );
  CHECK( gates[3u].name == "buffer" );
  CHECK( gates[3u].expression == "a" );
  CHECK( gates[3u].function._bits[0] == 2 );
  CHECK( gates[3u].num_vars == 1 );
  CHECK( gates[3u].area == 2.0 );
  CHECK( gates[3u].pins.size() == 1 );
  CHECK( gates[3u].pins[0u].name == "a" );
  CHECK( gates[3u].pins[0u].phase == phase_type::NONINV );
  CHECK( gates[3u].pins[0u].input_load == 1.0 );
  CHECK( gates[3u].pins[0u].max_load == 999.0 );
  CHECK( gates[3u].pins[0u].rise_block_delay == 1.0 );
  CHECK( gates[3u].pins[0u].rise_fanout_delay == 1.0 );
  CHECK( gates[3u].pins[0u].rise_block_delay == 1.0 );
  CHECK( gates[3u].pins[0u].rise_fanout_delay == 1.0 );
  CHECK( gates[3u].output_name == "O" );

  CHECK( gates[4u].id == 4u );
  CHECK( gates[4u].name == "and" );
  CHECK( gates[4u].expression == "a*b" );
  CHECK( gates[4u].function._bits[0] == 8 );
  CHECK( gates[4u].num_vars == 2 );
  CHECK( gates[4u].area == 5.0 );
  CHECK( gates[4u].pins.size() == 2 );
  CHECK( gates[4u].pins[0u].name == "a" );
  CHECK( gates[4u].pins[0u].phase == phase_type::NONINV );
  CHECK( gates[4u].pins[0u].input_load == 1.0 );
  CHECK( gates[4u].pins[0u].max_load == 999.0 );
  CHECK( gates[4u].pins[0u].rise_block_delay == 1.0 );
  CHECK( gates[4u].pins[0u].rise_fanout_delay == 1.0 );
  CHECK( gates[4u].pins[0u].rise_block_delay == 1.0 );
  CHECK( gates[4u].pins[0u].rise_fanout_delay == 1.0 );
  CHECK( gates[4u].pins[1u].name == "b" );
  CHECK( gates[4u].pins[1u].phase == phase_type::NONINV );
  CHECK( gates[4u].pins[1u].input_load == 1.0 );
  CHECK( gates[4u].pins[1u].max_load == 999.0 );
  CHECK( gates[4u].pins[1u].rise_block_delay == 1.0 );
  CHECK( gates[4u].pins[1u].rise_fanout_delay == 1.0 );
  CHECK( gates[4u].pins[1u].rise_block_delay == 1.0 );
  CHECK( gates[4u].pins[1u].rise_fanout_delay == 1.0 );
  CHECK( gates[4u].output_name == "Y" );

  CHECK( gates[5u].id == 5u );
  CHECK( gates[5u].name == "or" );
  CHECK( gates[5u].expression == "n1+n2" );
  CHECK( gates[5u].function._bits[0] == 0xe );
  CHECK( gates[5u].num_vars == 2 );
  CHECK( gates[5u].area == 5.0 );
  CHECK( gates[5u].pins.size() == 2 );
  CHECK( gates[5u].pins[0u].name == "n1" );
  CHECK( gates[5u].pins[0u].phase == phase_type::NONINV );
  CHECK( gates[5u].pins[0u].input_load == 1.0 );
  CHECK( gates[5u].pins[0u].max_load == 999.0 );
  CHECK( gates[5u].pins[0u].rise_block_delay == 1.0 );
  CHECK( gates[5u].pins[0u].rise_fanout_delay == 1.0 );
  CHECK( gates[5u].pins[0u].rise_block_delay == 1.0 );
  CHECK( gates[5u].pins[0u].rise_fanout_delay == 1.0 );
  CHECK( gates[5u].pins[1u].name == "n2" );
  CHECK( gates[5u].pins[1u].phase == phase_type::NONINV );
  CHECK( gates[5u].pins[1u].input_load == 1.0 );
  CHECK( gates[5u].pins[1u].max_load == 999.0 );
  CHECK( gates[5u].pins[1u].rise_block_delay == 0.98 );
  CHECK( gates[5u].pins[1u].rise_fanout_delay == 1.0 );
  CHECK( gates[5u].pins[1u].rise_block_delay == 0.98 );
  CHECK( gates[5u].pins[1u].rise_fanout_delay == 1.0 );
  CHECK( gates[5u].output_name == "Y" );
}

TEST_CASE( "skip gate with invalid formula", "[genlib_reader]" )
{
  std::vector<mockturtle::gate> gates;
  std::string const file{
      "GATE or 5 Y=(n1+n2; PIN n1 NONINV 1 999 1.0 1.0 1.0 1.0; PIN n2 NONINV 1 999 0.98 1.0 0.98 1.0\n" };

  std::istringstream in( file );
  auto const result = lorina::read_genlib( in, mockturtle::genlib_reader( gates ) );
  CHECK( result == lorina::return_code::success );

  CHECK( gates.size() == 0u );
}

TEST_CASE( "GENLIB outputs follow the first pin order in the current gate vector", "[genlib_reader]" )
{
  auto read = []( mockturtle::genlib_reader const& reader, std::string const& text ) {
    std::istringstream in( text );
    REQUIRE( lorina::read_genlib( in, reader ) == lorina::return_code::success );
  };
  std::string const carry = "GATE pair 3 C=a*b; PIN * NONINV 1 9 1 0 1 0\n";
  std::string const mask = "GATE pair 3 Y=a*!b; PIN b INV 2 9 3 4 5 6 PIN a NONINV 7 8 9 10 11 12\n";

  std::vector<mockturtle::gate> ab, ba;
  mockturtle::genlib_reader reader( ab );
  read( reader, carry );
  read( mockturtle::genlib_reader( ba ), mask );
  read( mockturtle::genlib_reader( ab ), mask );
  read( mockturtle::genlib_reader( ba ), carry );

  REQUIRE( ab.size() == 2u );
  REQUIRE( ba.size() == 2u );
  CHECK( ab[1].function._bits[0] == 0x2u );
  CHECK( ba[0].function._bits[0] == 0x4u );
  REQUIRE( ab[1].pins.size() == 2u );
  auto const& pins = ab[1].pins;
  CHECK( pins[0].name == "a" );
  CHECK( pins[0].phase == mockturtle::phase_type::NONINV );
  CHECK( pins[0].input_load == 7 );
  CHECK( pins[0].max_load == 8 );
  CHECK( pins[0].rise_block_delay == 9 );
  CHECK( pins[0].rise_fanout_delay == 10 );
  CHECK( pins[0].fall_block_delay == 11 );
  CHECK( pins[0].fall_fanout_delay == 12 );
  CHECK( pins[1].name == "b" );
  CHECK( pins[1].phase == mockturtle::phase_type::INV );
  CHECK( ba[1].pins.at( 0 ).name == "b" );
  CHECK( ba[1].pins.at( 1 ).name == "a" );

  ab.clear();
  read( reader, mask );
  read( reader, carry );
  REQUIRE( ab.size() == 2u );
  CHECK( ab[0].function._bits[0] == 0x4u );
  CHECK( ab[1].pins.at( 0 ).name == "b" );
}

TEST_CASE( "GENLIB aligns declared pins even if one output ignores an input", "[genlib_reader]" )
{
  /* Interleave two cells with opposite first outputs. Only Y depends on b. */
  std::istringstream in(
      "GATE P 1 X=a; PIN a NONINV 1 9 1 0 2 0 PIN b UNKNOWN 1 9 3 0 4 0\n"
      "GATE Q 1 Y=a*!b; PIN b INV 1 9 5 0 6 0 PIN a NONINV 1 9 7 0 8 0\n"
      "GATE P 1 Y=a*!b; PIN b INV 1 9 5 0 6 0 PIN a NONINV 1 9 7 0 8 0\n"
      "GATE Q 1 X=a; PIN a NONINV 1 9 1 0 2 0 PIN b UNKNOWN 1 9 3 0 4 0\n" );
  std::vector<mockturtle::gate> gates;
  REQUIRE( lorina::read_genlib( in, mockturtle::genlib_reader( gates ) ) == lorina::return_code::success );
  REQUIRE( gates.size() == 4u );
  for ( auto const& g : gates )
  {
    CHECK( g.num_vars == 2u );
    CHECK( g.function.num_vars() == 2u );
    auto const& b = g.pins.at( g.name == "P" ? 1 : 0 );
    CHECK( b.name == "b" );
    CHECK( b.fall_block_delay == ( g.output_name == "X" ? 4 : 6 ) );
  }
  CHECK( gates[0].function._bits[0] == 0xau );
  CHECK( gates[1].function._bits[0] == 0x4u );
  CHECK( gates[2].function._bits[0] == 0x2u );
  CHECK( gates[3].function._bits[0] == 0xcu );
}

TEST_CASE( "GENLIB warns and keeps local arcs when outputs cannot share input names", "[genlib_reader]" )
{
  std::istringstream in(
      "GATE D 1 X=a; PIN a NONINV 1 9 1 0 1 0 PIN a NONINV 1 9 2 0 2 0\n"
      "GATE D 1 Y=a*!b; PIN a NONINV 1 9 3 0 3 0 PIN b INV 1 9 4 0 4 0\n"
      "GATE E 1 X=a*b; PIN a NONINV 1 9 1 0 1 0 PIN a NONINV 1 9 2 0 2 0 PIN b NONINV 1 9 3 0 3 0\n"
      "GATE E 1 Y=a*!b; PIN b INV 1 9 4 0 4 0 PIN a NONINV 1 9 5 0 5 0 PIN a NONINV 1 9 6 0 6 0\n"
      "GATE F 1 X=a*b; PIN * NONINV 1 9 1 0 1 0\n"
      "GATE F 1 Y=c*!a; PIN c NONINV 1 9 2 0 2 0 PIN a INV 1 9 3 0 3 0\n"
      "GATE G 1 X=a; PIN * NONINV 1 9 1 0 1 0\n"
      "GATE G 1 skipped=(a*b; PIN * NONINV 1 9 1 0 1 0\n"
      "GATE G 1 Y=b*a; PIN * NONINV 1 9 1 0 1 0\n" );
  std::vector<mockturtle::gate> gates;
  std::ostringstream warnings;
  {
    struct restore_cerr
    {
      std::streambuf* previous;
      ~restore_cerr() { std::cerr.rdbuf( previous ); }
    } restore{ std::cerr.rdbuf( warnings.rdbuf() ) };
    REQUIRE( lorina::read_genlib( in, mockturtle::genlib_reader( gates ) ) == lorina::return_code::success );
  }
  REQUIRE( gates.size() == 8u );
  auto const messages = warnings.str();
  CHECK( messages.find( "'D'" ) != std::string::npos );
  CHECK( messages.find( "'E'" ) != std::string::npos );
  CHECK( messages.find( "'F'" ) != std::string::npos );
  CHECK( messages.find( "'G'" ) != std::string::npos );
  CHECK( messages.find( "skipped" ) == std::string::npos );

  CHECK( gates[0].pins.at( 0 ).rise_block_delay == 1 );
  CHECK( gates[0].pins.at( 1 ).rise_block_delay == 2 );
  CHECK( gates[1].function._bits[0] == 0x2u );
  CHECK( gates[1].pins.at( 1 ).name == "b" );
  CHECK( gates[1].pins.at( 1 ).rise_block_delay == 4 );
  CHECK( gates[3].function._bits[0] == 0x44u );
  CHECK( gates[3].pins.at( 0 ).name == "b" );
  CHECK( gates[3].pins.at( 0 ).rise_block_delay == 4 );
  CHECK( gates[3].pins.at( 1 ).rise_block_delay == 5 );
  CHECK( gates[3].pins.at( 2 ).rise_block_delay == 6 );
  CHECK( gates[5].function._bits[0] == 0x2u );
  CHECK( gates[5].pins.at( 0 ).name == "c" );
  CHECK( gates[5].pins.at( 1 ).name == "a" );
  CHECK( gates[7].pins.at( 0 ).name == "b" );
  CHECK( gates[7].pins.at( 1 ).name == "a" );
}
