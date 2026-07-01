#include "../../inc/parser/json_parser.hpp"
#include "../../inc/parser/utils.hpp"
#include <boost/json.hpp>
#include "../../inc/function/function_v2.hpp"


boost::json::object get_json_object(std::string data)
{
    boost::json::object json_object;

    boost::json::parse_options opt;
    opt.allow_comments = true;

    try 
    {
        boost::json::value json_data = boost::json::parse(data, boost::json::make_shared_resource<boost::json::monotonic_resource>(), opt);
        json_object = json_data.as_object();
    } 
    catch (const boost::system::system_error& e) 
    {
        throw std::runtime_error("Error while parsing the JSON file");
    }

    return json_object;
}

std::string get_name_of_object(boost::json::object& json_object)
{
    return boost::json::value_to<std::string>(json_object["name"]);
}

std::vector<boost::json::object> get_arguments_of_object(boost::json::object& json_object)
{

    assert(json_object.if_contains("arguments") && json_object["arguments"].is_array());

    std::vector<boost::json::object> argument_objects;
    boost::json::array json_arguments = json_object["arguments"].as_array();   
    for (const auto& json_argument : json_arguments) 
    {
        argument_objects.emplace_back(json_argument.as_object());
    }
    return argument_objects;
}

std::string get_type_of_object(boost::json::object& json_object)
{
    return boost::json::value_to<std::string>(json_object["type"]);
}

std::vector<std::string> get_annotation_of_object(boost::json::object& json_object)
{
    std::vector<std::string> annotations;
    auto json_annotations = json_object["annotation"].as_array();
    std::transform(json_annotations.begin(), json_annotations.end(), std::back_inserter(annotations), [](const auto& t){return boost::json::value_to<std::string>(t);});
    return annotations;
}


FunctionDescription parse_json_function_description(boost::json::object& json_object)
{
    return FunctionDescription(boost::json::value_to<std::string>(json_object["function_name"]));
}

FunctionInputs parse_json_function_inputs(boost::json::object& json_object)
{

    assert(json_object.if_contains("inputs") && json_object["inputs"].is_array());

    boost::json::array json_inputs = json_object["inputs"].as_array();   

    std::vector<std::string> names;
    std::vector<std::string> types;
    std::vector<uint32_t> amount_elts;
    std::vector<std::vector<std::string>> annotations;

    for (const auto& json_input : json_inputs) 
    {
        boost::json::object input_obj = json_input.as_object();
        names.emplace_back(get_name_of_object(input_obj));
        std::string type_and_size = get_type_of_object(input_obj);
        types.emplace_back(type_and_size);
        amount_elts.emplace_back(std::stoi(get_last_substring_between(type_and_size, "[", "]")));
        annotations.emplace_back(get_annotation_of_object(input_obj));
    }
    return FunctionInputs(names, types, amount_elts, annotations);
}

FunctionInternalArgument parse_json_internal_argument(boost::json::object& json_object)
{
    std::vector<std::string> argument_annotation = get_annotation_of_object(json_object);
    std::string argument_type_and_size = get_type_of_object(json_object);
    std::string argument_type = argument_type_and_size;
    uint32_t argument_amount_elts = std::stoi(get_last_substring_between(argument_type_and_size, "[", "]"));

    return FunctionInternalArgument(argument_type, argument_amount_elts, argument_annotation);
}

FunctionInternalCalls parse_json_function_internal_calls(boost::json::object& json_object)
{
    assert(json_object.if_contains("internal_functions") && json_object["internal_functions"].is_array());

    std::unordered_map<std::string, std::pair<std::vector<FunctionInternalArgument>, FunctionInternalReturn>> internal_function_calls;

    boost::json::array json_internal_functions = json_object["internal_functions"].as_array();   

    for (const auto& json_internal_function : json_internal_functions) 
    {
        std::vector<FunctionInternalArgument> function_arguments;

        boost::json::object function_obj = json_internal_function.as_object();
        std::string name = get_name_of_object(function_obj);
        std::vector<boost::json::object> argument_objs = get_arguments_of_object(function_obj);
        std::transform(argument_objs.begin(), argument_objs.end(), std::back_inserter(function_arguments), [](auto& t){return parse_json_internal_argument(t);});

        internal_function_calls.insert_or_assign(name, std::make_pair(function_arguments, FunctionInternalReturn()));
    }

    return FunctionInternalCalls(internal_function_calls);
}

JsonData parse_json(const ParserConfig config)
{
    auto json_file = get_file(config.m_json_path);
    auto json_data = get_file_data(json_file);
    auto json_object = get_json_object(json_data);

    FunctionDescription function_description = parse_json_function_description(json_object);
    FunctionInputs function_inputs = parse_json_function_inputs(json_object);
    FunctionInternalCalls function_internal_calls = parse_json_function_internal_calls(json_object);

    return JsonData{function_description, function_inputs, function_internal_calls};

}