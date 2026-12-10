
#define LIBEVENTS_PARSER_DEBUG_PRINTF printf

#include "parse/parser.h"

#include <events_generated.h>
#include <gtest/gtest.h>

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <functional>
#include <iomanip>
#include <limits>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

std::string getTestJsonFile()
{
    // Get directory of this source file
    const std::string this_file = __FILE__;
    const size_t last_slash_idx = this_file.rfind('/');
    assert(std::string::npos != last_slash_idx);
    const std::string this_directory = this_file.substr(0, last_slash_idx);

    return this_directory + "/../../test.json";
}

TEST(Parser, BasicAssertions)
{
    events::parser::Parser p;
    bool ret = p.loadDefinitionsFile(getTestJsonFile());
    ASSERT_TRUE(ret);

    p.setProfile("dev");

    p.formatters().url = [](const std::string& content, const std::string& link) {
        printf("formatting url: link=%s, content=%s\n", content.c_str(), link.c_str());
        return "#" + content + "<link=" + link + ">#";
    };

    {
        const auto event = events::test::create_test1<events::EventType>(events::Log::Info);

        std::unique_ptr<events::parser::ParsedEvent> parsed_event = p.parse(event);
        ASSERT_TRUE(parsed_event);
        EXPECT_EQ(parsed_event->id(), event.id);
        EXPECT_EQ(event.id, (2306236 | (1 << 24)));
        EXPECT_EQ(parsed_event->name(), "test1");
        EXPECT_EQ(parsed_event->group(), "default");
        ASSERT_EQ(parsed_event->numArguments(), 0);
        printf("message=%s\n", parsed_event->message().c_str());
        printf("description=%s\n", parsed_event->description().c_str());
        EXPECT_EQ(parsed_event->message(), "Test");
        EXPECT_EQ(parsed_event->description(), "");
    }

    {
        int8_t a = -3;
        int16_t b = -9238;
        int32_t c = 832223;
        int64_t d = -9277377287318721;
        float e = 3423423.3423f;
        const auto event = events::test::create_test2<events::EventType>(events::Log::Info, a, b, c, d, e);

        std::unique_ptr<events::parser::ParsedEvent> parsed_event = p.parse(event);
        ASSERT_TRUE(parsed_event);
        EXPECT_EQ(parsed_event->id(), event.id);
        EXPECT_EQ(event.id, (2307445 | (1 << 24)));
        EXPECT_EQ(parsed_event->name(), "test2");
        EXPECT_EQ(parsed_event->group(), "default");

        ASSERT_EQ(parsed_event->numArguments(), 5);
        EXPECT_EQ(parsed_event->argument(0).type, events::parser::BaseType::int8_t);
        EXPECT_EQ(parsed_event->argumentValue(0).value.val_int8_t, a);
        EXPECT_EQ(parsed_event->argument(1).type, events::parser::BaseType::int16_t);
        EXPECT_EQ(parsed_event->argumentValue(1).value.val_int16_t, b);
        EXPECT_EQ(parsed_event->argument(2).type, events::parser::BaseType::int32_t);
        EXPECT_EQ(parsed_event->argumentValue(2).value.val_int32_t, c);
        EXPECT_EQ(parsed_event->argument(3).type, events::parser::BaseType::int64_t);
        EXPECT_EQ(parsed_event->argumentValue(3).value.val_int64_t, d);
        EXPECT_EQ(parsed_event->argument(4).type, events::parser::BaseType::float_t);
        EXPECT_EQ(parsed_event->argumentValue(4).value.val_float, e);

        printf("message=%s\n", parsed_event->message().c_str());
        printf("description=%s\n", parsed_event->description().c_str());
        EXPECT_EQ(parsed_event->message(), "Arguments: -3 -9238 832223 -9277377287318721 3423423.25");
        EXPECT_EQ(parsed_event->description(), "test\n<{}PARAM#www.test.com<link=www.test.com>#");

        int8_t a2;
        int16_t b2;
        int32_t c2;
        int64_t d2;
        float e2;
        events::test::decode_test2(event, a2, b2, c2, d2, e2);
        EXPECT_TRUE(a == a2 && b == b2 && c == c2 && d == d2 && e == e2);
    }

    {
        uint8_t a = 42;
        float b = 321.3134554f;
        uint16_t c = 9182;
        uint32_t d = 663281;
        uint64_t e = 2834873473267162;
        const auto event = events::test::create_test3<events::EventType>(events::Log::Info, a, b, c, d, e);

        std::unique_ptr<events::parser::ParsedEvent> parsed_event = p.parse(event);
        ASSERT_TRUE(parsed_event);
        EXPECT_EQ(parsed_event->id(), event.id);
        EXPECT_EQ(event.id, (2307042 | (1 << 24)));
        EXPECT_EQ(parsed_event->name(), "test3");
        EXPECT_EQ(parsed_event->group(), "default");

        ASSERT_EQ(parsed_event->numArguments(), 5);
        EXPECT_EQ(parsed_event->argument(0).type, events::parser::BaseType::uint8_t);
        EXPECT_EQ(parsed_event->argumentValue(0).value.val_uint8_t, a);
        EXPECT_EQ(parsed_event->argument(1).type, events::parser::BaseType::float_t);
        EXPECT_EQ(parsed_event->argumentValue(1).value.val_float, b);
        EXPECT_EQ(parsed_event->argument(2).type, events::parser::BaseType::uint16_t);
        EXPECT_EQ(parsed_event->argumentValue(2).value.val_uint16_t, c);
        EXPECT_EQ(parsed_event->argument(3).type, events::parser::BaseType::uint32_t);
        EXPECT_EQ(parsed_event->argumentValue(3).value.val_uint32_t, d);
        EXPECT_EQ(parsed_event->argument(4).type, events::parser::BaseType::uint64_t);
        EXPECT_EQ(parsed_event->argumentValue(4).value.val_uint64_t, e);

        printf("message=%s\n", parsed_event->message().c_str());
        printf("description=%s\n", parsed_event->description().c_str());
        EXPECT_EQ(parsed_event->message(), "Arguments: 42 321.3 9182 663281 2834873473267162");
        EXPECT_EQ(parsed_event->description(), "#url<link=www.test.com/a/b/c?x=1>#\nkeep this. P");

        uint8_t a2;
        float b2;
        uint16_t c2;
        uint32_t d2;
        uint64_t e2;
        events::test::decode_test3(event, a2, b2, c2, d2, e2);
        EXPECT_TRUE(a == a2 && b == b2 && c == c2 && d == d2 && e == e2);
    }

    {
        events::test2::enums::enum_bitfield_t a =
            events::test2::enums::enum_bitfield_t::bit2 | events::test2::enums::enum_bitfield_t::bit3;
        const auto event = events::test::create_test4<events::EventType>(events::Log::Info, a);

        std::unique_ptr<events::parser::ParsedEvent> parsed_event = p.parse(event);
        ASSERT_TRUE(parsed_event);
        EXPECT_EQ(parsed_event->id(), event.id);
        EXPECT_EQ(event.id, (2307043 | (1 << 24)));
        EXPECT_EQ(parsed_event->name(), "test4");

        ASSERT_EQ(parsed_event->numArguments(), 1);
        EXPECT_EQ(parsed_event->argument(0).type, events::parser::BaseType::uint8_t);
        EXPECT_TRUE(parsed_event->argument(0).isEnum());
        EXPECT_EQ(parsed_event->argument(0).enum_def->name, "enum_bitfield_t");
        EXPECT_EQ(parsed_event->argument(0).enum_def->event_namespace, "test2");
        EXPECT_TRUE(parsed_event->argument(0).enum_def->is_bitfield);
        EXPECT_EQ(parsed_event->argument(0).enum_def->type, events::parser::BaseType::uint8_t);
        EXPECT_EQ(parsed_event->argumentValue(0).value.val_uint8_t, (uint8_t)a);

        printf("message=%s\n", parsed_event->message().c_str());
        printf("description=%s\n", parsed_event->description().c_str());
        EXPECT_EQ(parsed_event->message(), "Bitfield value: Bit 2/ Bit 3");
        EXPECT_EQ(parsed_event->description(), "");

        EXPECT_TRUE(a & events::test2::enums::enum_bitfield_t::bit2);
    }

    {
        float a = 16.423f;
        float b = 9472.3245894327f;
        int8_t c = -54;
        uint64_t d = 4613686018427387904;
        const auto event = events::test::create_test5<events::EventType>(events::Log::Info, a, b, c, d);

        // customize unit formatters
        p.formatters().float_value_with_unit = [](float value, int num_decimal_digits, const std::string& unit) {
            std::ostringstream argument_stream;
            if (unit == "m_v") {  // vertical distance
                argument_stream << std::fixed << std::setprecision(num_decimal_digits + 3) << (value / 1000.f)
                                << " kilometers";
            } else if (num_decimal_digits >= 0) {
                argument_stream << std::fixed << std::setprecision(num_decimal_digits) << value << " " << unit;
            } else {
                argument_stream << value << " " << unit;
            }
            return argument_stream.str();
        };
        p.formatters().int_value_with_unit = [](int64_t value, const std::string& unit) {
            std::ostringstream argument_stream;
            if (unit == "m") {
                argument_stream << value << " meters";
            } else if (unit == "m/s") {
                argument_stream << value << " meters per second";
            } else {
                argument_stream << value << " " << unit;
            }
            return argument_stream.str();
        };

        std::unique_ptr<events::parser::ParsedEvent> parsed_event = p.parse(event);
        ASSERT_TRUE(parsed_event);
        EXPECT_EQ(parsed_event->id(), event.id);
        EXPECT_EQ(event.id, (2307044 | (1 << 24)));
        EXPECT_EQ(parsed_event->name(), "test5");
        EXPECT_EQ(parsed_event->group(), "default");

        ASSERT_EQ(parsed_event->numArguments(), 4);
        EXPECT_EQ(parsed_event->argument(0).type, events::parser::BaseType::float_t);
        EXPECT_EQ(parsed_event->argumentValue(0).value.val_float, a);
        EXPECT_EQ(parsed_event->argument(1).type, events::parser::BaseType::float_t);
        EXPECT_EQ(parsed_event->argumentValue(1).value.val_float, b);
        EXPECT_EQ(parsed_event->argument(2).type, events::parser::BaseType::int8_t);
        EXPECT_EQ(parsed_event->argumentValue(2).value.val_int8_t, c);
        EXPECT_EQ(parsed_event->argument(3).type, events::parser::BaseType::uint64_t);
        EXPECT_EQ(parsed_event->argumentValue(3).value.val_uint64_t, d);

        printf("message=%s\n", parsed_event->message().c_str());
        printf("description=%s\n", parsed_event->description().c_str());
        EXPECT_EQ(parsed_event->message(), "Testing units: 16.423 m");
        EXPECT_EQ(parsed_event->description(), R"STR(0.016423 kilometers 16.423 C
9472.324219 m^2
-54 meters
4613686018427387904 meters per second)STR");

        p.formatters().float_value_with_unit = nullptr;
        p.formatters().int_value_with_unit = nullptr;
    }

    {
        const auto a = events::test2::enums::enum_t::one;
        const auto b = events::test2::enums::enum_t::large;
        const auto event =
            events::test::create_test_enum<events::EventType>({events::Log::Info, events::LogInternal::Warning}, a, b);

        std::unique_ptr<events::parser::ParsedEvent> parsed_event = p.parse(event);
        ASSERT_TRUE(parsed_event);
        EXPECT_EQ(parsed_event->id(), event.id);
        EXPECT_EQ(event.id, (1531103 | (1 << 24)));
        EXPECT_EQ(parsed_event->name(), "test_enum");
        EXPECT_EQ(parsed_event->group(), "custom_group");

        ASSERT_EQ(parsed_event->numArguments(), 2);
        EXPECT_EQ(parsed_event->argument(0).type, events::parser::BaseType::uint64_t);
        EXPECT_TRUE(parsed_event->argument(0).isEnum());
        EXPECT_EQ(parsed_event->argument(0).enum_def->name, "enum_t");
        EXPECT_EQ(parsed_event->argument(0).enum_def->event_namespace, "test2");
        EXPECT_EQ(parsed_event->argument(0).enum_def->type, events::parser::BaseType::uint64_t);
        EXPECT_EQ(parsed_event->argumentValue(0).value.val_uint64_t, (uint64_t)a);

        EXPECT_EQ(parsed_event->argument(1).type, events::parser::BaseType::uint64_t);
        EXPECT_TRUE(parsed_event->argument(1).isEnum());
        EXPECT_EQ(parsed_event->argument(1).enum_def->name, "enum_t");
        EXPECT_EQ(parsed_event->argument(1).enum_def->event_namespace, "test2");
        EXPECT_EQ(parsed_event->argument(1).enum_def->type, events::parser::BaseType::uint64_t);
        EXPECT_EQ(parsed_event->argumentValue(1).value.val_uint64_t, (uint64_t)b);

        printf("message=%s\n", parsed_event->message().c_str());
        printf("description=%s\n", parsed_event->description().c_str());
        EXPECT_EQ(parsed_event->message(), "Event using enums. Enum values: One value, Large value");
        EXPECT_EQ(parsed_event->description(), "");

        events::test2::enums::enum_t a2;
        events::test2::enums::enum_t b2;
        events::test::decode_test_enum(event, a2, b2);
        EXPECT_TRUE(a == a2 && b == b2);
    }
}

TEST(Parser, Escaping)
{
    events::parser::Parser p;
    bool ret = p.loadDefinitionsFile(getTestJsonFile());
    ASSERT_TRUE(ret);

    p.setProfile("dev");

    p.formatters().escape = [](const std::string& str) { return '[' + str + ']'; };

    {
        const auto event = events::test::create_test1<events::EventType>(events::Log::Info);

        std::unique_ptr<events::parser::ParsedEvent> parsed_event = p.parse(event);
        ASSERT_TRUE(parsed_event);

        printf("message=%s\n", parsed_event->message().c_str());
        printf("description=%s\n", parsed_event->description().c_str());
        EXPECT_EQ(parsed_event->message(), "[Test]");
        EXPECT_EQ(parsed_event->description(), "");
    }

    {
        int8_t a = -3;
        int16_t b = -9238;
        int32_t c = 832223;
        int64_t d = -9277377287318721;
        float e = 3423423.3423f;
        const auto event = events::test::create_test2<events::EventType>(events::Log::Info, a, b, c, d, e);

        std::unique_ptr<events::parser::ParsedEvent> parsed_event = p.parse(event);
        ASSERT_TRUE(parsed_event);

        printf("message=%s\n", parsed_event->message().c_str());
        printf("description=%s\n", parsed_event->description().c_str());
        EXPECT_EQ(parsed_event->message(), "[Arguments: ]-3[ ]-9238[ ]832223[ ]-9277377287318721[ ]3423423.25");
        EXPECT_EQ(parsed_event->description(), "[test\n<{}][PARAM][www.test.com]");
    }

    {
        uint8_t a = 42;
        float b = 321.3134554f;
        uint16_t c = 9182;
        uint32_t d = 663281;
        uint64_t e = 2834873473267162;
        const auto event = events::test::create_test3<events::EventType>(events::Log::Info, a, b, c, d, e);

        std::unique_ptr<events::parser::ParsedEvent> parsed_event = p.parse(event);
        ASSERT_TRUE(parsed_event);

        auto prev_url_formatter = p.formatters().url;
        p.formatters().url = [](const std::string& content, const std::string& link) {
            return "#" + content + "<link=" + link + ">#";
        };

        printf("message=%s\n", parsed_event->message().c_str());
        printf("description=%s\n", parsed_event->description().c_str());
        EXPECT_EQ(parsed_event->message(), "[Arguments: ]42[ ]321.3[ ]9182[ ]663281[ ]2834873473267162");
        EXPECT_EQ(parsed_event->description(), "#[url]<link=www.test.com/a/b/c?x=1>#[\n][keep this. ][P][\n\n ]");

        p.formatters().url = prev_url_formatter;
    }

    {
        events::test2::enums::enum_bitfield_t a =
            events::test2::enums::enum_bitfield_t::bit2 | events::test2::enums::enum_bitfield_t::bit3;
        const auto event = events::test::create_test4<events::EventType>(events::Log::Info, a);

        std::unique_ptr<events::parser::ParsedEvent> parsed_event = p.parse(event);
        ASSERT_TRUE(parsed_event);

        printf("message=%s\n", parsed_event->message().c_str());
        printf("description=%s\n", parsed_event->description().c_str());
        EXPECT_EQ(parsed_event->message(), "[Bitfield value: ]Bit 2/ Bit 3");
        EXPECT_EQ(parsed_event->description(), "");

        EXPECT_TRUE(a & events::test2::enums::enum_bitfield_t::bit2);
    }

    {
        float a = 16.423f;
        float b = 9472.3245894327f;
        int8_t c = -54;
        uint64_t d = 4613686018427387904;
        const auto event = events::test::create_test5<events::EventType>(events::Log::Info, a, b, c, d);

        std::unique_ptr<events::parser::ParsedEvent> parsed_event = p.parse(event);
        ASSERT_TRUE(parsed_event);

        printf("message=%s\n", parsed_event->message().c_str());
        printf("description=%s\n", parsed_event->description().c_str());
        EXPECT_EQ(parsed_event->message(), "[Testing units: ]16.423 m");
        EXPECT_EQ(parsed_event->description(), R"STR(16.423 m[ ]16.423 C[
]9472.324219 m^2[
]-54 m[
]4613686018427387904 m/s)STR");
    }

    {
        const auto a = events::test2::enums::enum_t::one;
        const auto b = events::test2::enums::enum_t::large;
        const auto event =
            events::test::create_test_enum<events::EventType>({events::Log::Info, events::LogInternal::Warning}, a, b);

        std::unique_ptr<events::parser::ParsedEvent> parsed_event = p.parse(event);
        ASSERT_TRUE(parsed_event);
        EXPECT_EQ(parsed_event->id(), event.id);

        printf("message=%s\n", parsed_event->message().c_str());
        printf("description=%s\n", parsed_event->description().c_str());
        EXPECT_EQ(parsed_event->message(), "[Event using enums. Enum values: ]One value[, ]Large value");
        EXPECT_EQ(parsed_event->description(), "");
    }
}

namespace
{
// Definitions with one event, under the given component and event keys
std::string eventDefinitions(const std::string& component_key, const std::string& event_key)
{
    return R"({"version":2,"components":{")" + component_key +
           R"(":{"namespace":"m","event_groups":{"default":{"events":{")" + event_key +
           R"(":{"name":"done","message":"Done"}}}}}}})";
}

// Definitions with an enum entry under the given key, and event 1 of component 50 with an argument of that enum
std::string enumDefinitions(const std::string& entry_key)
{
    return R"({"version":2,"components":{"50":{"namespace":"m","enums":{"r_t":{"type":"uint64_t","entries":{")" +
           entry_key + R"(":{"name":"a","description":"a"}}}},"event_groups":{"default":{"events":{"1":{)" +
           R"("name":"done","message":"Done","arguments":[{"type":"r_t","name":"r"}]}}}}}}})";
}

// Definitions with a navigation mode group under the given key, containing mode 1
std::string modeGroupDefinitions(const std::string& group_key)
{
    return R"({"version":2,"components":{"50":{"namespace":"m","navigation_mode_groups":{"groups":{")" + group_key +
           R"(":[1]}}}}})";
}

events::EventType eventWithId(uint32_t id)
{
    events::EventType event{};
    event.id = id;
    return event;
}
}  // namespace

TEST(Parser, KeysThatAreNotDecimalNumbersFailTheLoad)
{
    // Given each kind of numeric key, and keys outside the schema's "^[0-9]+$"
    const std::vector<std::pair<std::string, std::function<std::string(const std::string&)>>> key_kinds{
        {"component", [](const std::string& key) { return eventDefinitions(key, "1"); }},
        {"event", [](const std::string& key) { return eventDefinitions("50", key); }},
        {"enum entry", enumDefinitions},
        {"navigation mode group", modeGroupDefinitions},
    };
    const std::vector<std::string> malformed_keys{"",   "x",  "one", "a",  "manual", "1x",
                                                  "-1", "+1", " 1",  "1 ", "0x10",   "1.0"};

    for (const auto& kind : key_kinds) {
        for (const auto& key : malformed_keys) {
            SCOPED_TRACE(kind.first + " key \"" + key + "\"");
            events::parser::Parser p;

            // When loading definitions with that key
            const bool loaded = p.loadDefinitions(kind.second(key));

            // Then the load fails (an escaping exception would fail the test)
            EXPECT_FALSE(loaded);
        }
    }
}

TEST(Parser, KeysAboveTheirRangeFailTheLoad)
{
    // Given keys just above the range of their kind, and keys above 64 bits
    const std::vector<std::pair<std::string, std::string>> definitions_by_key{
        {"component 256", eventDefinitions("256", "1")},
        {"component 1000", eventDefinitions("1000", "1")},
        {"event 16777216", eventDefinitions("50", "16777216")},
        {"event 10^23 - 1", eventDefinitions("50", "99999999999999999999999")},
        {"enum entry 2^64", enumDefinitions("18446744073709551616")},
        {"enum entry 10^23 - 1", enumDefinitions("99999999999999999999999")},
        {"navigation mode group 2^31", modeGroupDefinitions("2147483648")},
        {"navigation mode group 2^64", modeGroupDefinitions("18446744073709551616")},
    };

    for (const auto& definitions : definitions_by_key) {
        SCOPED_TRACE(definitions.first);
        events::parser::Parser p;

        // When loading them
        const bool loaded = p.loadDefinitions(definitions.second);

        // Then the load fails
        EXPECT_FALSE(loaded);
    }
}

TEST(Parser, ComponentAndEventKeysAtTheirLimitsLoad)
{
    // Given component 255 with event 16777215, the largest IDs an event can carry
    events::parser::Parser p;
    const std::string definitions = eventDefinitions("255", "16777215");

    // When loading them
    const bool loaded = p.loadDefinitions(definitions);

    // Then they load as event ID 0xffffffff
    ASSERT_TRUE(loaded);
    const auto parsed_event = p.parse(eventWithId(0xffffffff));
    ASSERT_TRUE(parsed_event);
    EXPECT_EQ(parsed_event->name(), "done");
}

TEST(Parser, KeysWithLeadingZerosLoadWithTheirDecimalValue)
{
    // Given component "050" with event "0001"
    events::parser::Parser p;
    const std::string definitions = eventDefinitions("050", "0001");

    // When loading them
    const bool loaded = p.loadDefinitions(definitions);

    // Then they load as event 1 of component 50
    ASSERT_TRUE(loaded);
    EXPECT_TRUE(p.parse(eventWithId((50u << 24) | 1u)));
}

TEST(Parser, EnumEntryKeyAtItsLimitLoads)
{
    // Given an enum entry keyed by the largest 64-bit value
    events::parser::Parser p;
    const std::string definitions = enumDefinitions("18446744073709551615");

    // When loading it
    const bool loaded = p.loadDefinitions(definitions);

    // Then the enum has an entry with that value
    ASSERT_TRUE(loaded);
    const auto parsed_event = p.parse(eventWithId((50u << 24) | 1u));
    ASSERT_TRUE(parsed_event);
    ASSERT_EQ(parsed_event->numArguments(), 1);
    ASSERT_TRUE(parsed_event->argument(0).isEnum());
    EXPECT_EQ(parsed_event->argument(0).enum_def->entries.count(std::numeric_limits<uint64_t>::max()), 1u);
}

TEST(Parser, NavigationModeGroupKeyAtItsLimitLoads)
{
    // Given a navigation mode group keyed by the largest int
    events::parser::Parser p;
    const std::string definitions = modeGroupDefinitions("2147483647");

    // When loading it
    const bool loaded = p.loadDefinitions(definitions);

    // Then component 50 has that group, with mode 1
    ASSERT_TRUE(loaded);
    const auto groups = p.navigationModeGroups(50).groups;
    ASSERT_EQ(groups.count(std::numeric_limits<int>::max()), 1u);
    EXPECT_EQ(groups.at(std::numeric_limits<int>::max()), std::set<uint32_t>{1u});
}

TEST(Parser, EventGroupWithoutEventsDefinesNoEvents)
{
    // Given a group without "events" (allowed by the schema) before, then after, a group with event 1
    const std::vector<std::string> files{
        R"({"version":2,"components":{"50":{"namespace":"m","event_groups":{"empty":{},)"
        R"("with_events":{"events":{"1":{"name":"done","message":"Done"}}}}}}})",
        R"({"version":2,"components":{"50":{"namespace":"m","event_groups":{"default":{"events":{"1":{)"
        R"("name":"done","message":"Done"}}},"other":{}}}}})",
    };

    for (const auto& definitions : files) {
        SCOPED_TRACE(definitions);
        events::parser::Parser p;

        // When loading them
        const bool loaded = p.loadDefinitions(definitions);

        // Then they load, with the event of the other group
        ASSERT_TRUE(loaded);
        const auto parsed_event = p.parse(eventWithId((50u << 24) | 1u));
        ASSERT_TRUE(parsed_event);
        EXPECT_EQ(parsed_event->name(), "done");
    }
}

TEST(Parser, EventGroupThatIsNotAnObjectFailsTheLoad)
{
    // Given an event group that is a number
    events::parser::Parser p;
    const std::string definitions =
        R"({"version":2,"components":{"50":{"namespace":"m","event_groups":{"default":5}}}})";

    // When loading it
    const bool loaded = p.loadDefinitions(definitions);

    // Then the load fails
    EXPECT_FALSE(loaded);
}
