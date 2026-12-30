#include "supy/stdlib.hpp"
#include <cassert>
#include <limits>
#include <stdexcept>
#include <cstdint>
#include <random>
#include <string>
#include <vector>
int main(){
 using namespace supy::stdlib;
 assert(strings::trim("  SUPY \n")=="SUPY");
 assert(strings::join(strings::split("a,b",','),"-")=="a-b");
 assert(strings::replace_all("a-b-a","a","x")=="x-b-x");
 assert(math::checked_add(20,22)==42 && math::checked_sub(20,22)==-2);
 assert(math::checked_mul(-7,6)==-42 && math::checked_div(-42,6)==-7);
 assert(math::checked_mod(17,5)==2 && math::checked_mod(std::numeric_limits<std::int64_t>::min(),-1)==0);
 assert(math::checked_abs(-9)==9 && math::checked_pow(3,4)==81 && math::checked_pow(7,0)==1);
 assert(math::gcd(18,12)==6);
 bool overflow=false; try { (void)math::checked_mul(std::numeric_limits<std::int64_t>::min(),-1); } catch(const std::overflow_error&) { overflow=true; } assert(overflow);
 overflow=false; try { (void)math::checked_div(std::numeric_limits<std::int64_t>::min(),-1); } catch(const std::overflow_error&) { overflow=true; } assert(overflow);
 overflow=false; try { (void)math::checked_abs(std::numeric_limits<std::int64_t>::min()); } catch(const std::overflow_error&) { overflow=true; } assert(overflow);
 bool zero_division=false; try { (void)math::checked_div(1,0); } catch(const std::domain_error&) { zero_division=true; } assert(zero_division);
 zero_division=false; try { (void)math::checked_mod(1,0); } catch(const std::domain_error&) { zero_division=true; } assert(zero_division);
 assert(math::clamp(12,0,10)==10);
 assert(statistics::mean({2,4,6}).value()==4.0);
 assert(statistics::median({9,1,5}).value()==5.0);
 assert(collections::contains(std::vector<int>{1,2},2));
 assert(collections::unique_stable(std::vector<int>{1,1,2}).size()==2);
 Option<int> some=7; assert(value_or_throw(some)==7);
 auto good=Result<int>::ok(42); auto bad=Result<int>::err("failure");
 auto text_result=Result<std::string>::ok("works");
 assert(good.value()==42 && !bad.has_value() && bad.error()=="failure" && text_result.value()=="works");
 std::vector<std::uint8_t> raw{0,15,255}, decoded;
 assert(bytes::to_hex(raw)=="000fff" && bytes::from_hex("000fff",decoded) && decoded==raw);
 assert(!bytes::from_hex("0xz",decoded));
 assert(encoding::valid_utf8("hello") && !encoding::valid_utf8(std::string("\xC0",1)));
 assert(format::concat("SUPY ",42)=="SUPY 42");
 assert(validation::identifier("_value9") && !validation::identifier("9value"));
 assert(hash::fnv1a64("hello")==0xa430d84680aabd0bULL);
 assert(numeric::parse_i64("-42").value()==-42 && !numeric::parse_i64("42x"));
 assert(path::normalize("a/./b/../c")=="a/c");
 std::vector<std::string> row; assert(csv::parse_row("a,\"b,c\",d",row) && row.size()==3 && row[1]=="b,c");
 assert(!csv::parse_row("\"unfinished",row));
 assert(json::escape("a\"b\n")=="a\\\"b\\n");
 ByteBuffer buffer; buffer.write_u32(0x12345678); assert(buffer.read_u32().value()==0x12345678 && !buffer.read_u32());
 assert(regex::full_match("abc[12]","abc\\[[0-9]+\\]"));
 assert(time::unix_millis()>0);
 std::mt19937_64 rng(123); auto id=uuid::v4(rng); assert(id.size()==36 && id[14]=='4');
 assert(sql::placeholders("VALUES (",3).text=="VALUES (?, ?, ?" && sql::valid_identifier("student_1") && !sql::valid_identifier("x;DROP"));
 assert(sql::placeholders("VALUES (",2).parameter_count()==2);
 assert(sql::valid_qualified_identifier("school.students") && !sql::valid_qualified_identifier("students;DROP"));
 auto query=sql::Query::select({"id","name"},"school.students");
 query.where_equal("age",std::int64_t{17}).where_equal("active",true).limit(25);
 auto prepared=query.build();
 assert(prepared.text=="SELECT id, name FROM school.students WHERE age = ? AND active = ? LIMIT 25");
 assert(prepared.parameter_count()==2);
 assert(std::get<std::int64_t>(prepared.parameters[0])==17 && std::get<bool>(prepared.parameters[1]));
 bool bad_sql_identifier=false;
 try { (void)sql::Query::select({"id; DROP TABLE students"},"students"); }
 catch(const std::invalid_argument&) { bad_sql_identifier=true; }
 assert(bad_sql_identifier);
 bool invalid_query_order=false;
 try { auto q=sql::Query::select({"id"},"students"); q.limit(3).where_equal("id",std::int64_t{1}); }
 catch(const std::logic_error&) { invalid_query_order=true; }
 assert(invalid_query_order);
 assert(html::escape("<SUPY & \"web\">")== "&lt;SUPY &amp; &quot;web&quot;&gt;");
 assert(html::element("p","Hello <SUPY>")=="<p>Hello &lt;SUPY&gt;</p>");
 bool unsafe_html_tag=false;
 try { (void)html::element("script","alert(1)"); }
 catch(const std::invalid_argument&) { unsafe_html_tag=true; }
 assert(unsafe_html_tag);
 assert(css::declaration("color","#123456")=="color: #123456;");
 assert(!css::safe_value("red; background: url(https://example.invalid)"));
 assert(javascript::string_literal("a\"b\\n")=="\"a\\\"b\\\\n\"");
 assert(javascript::const_string("greeting","Hello")=="const greeting = \"Hello\";");
 bool reserved_js_name=false;
 try { (void)javascript::const_string("class","bad"); }
 catch(const std::invalid_argument&) { reserved_js_name=true; }
 assert(reserved_js_name);
 assert(url::encode_component("a b/c")=="a%20b%2Fc");
 std::string decoded_url="unchanged";
 assert(url::decode_component("a%20b%2Fc",decoded_url) && decoded_url=="a b/c");
 assert(!url::decode_component("%Q0",decoded_url) && decoded_url=="a b/c");
 auto blue=color::from_hex("#1234AB");
 assert(blue && blue->r==0x12 && blue->g==0x34 && blue->b==0xAB && blue->a==255);
 assert(!color::from_hex("#12XZAB"));
 assert(units::celsius_to_fahrenheit(0).value()==32.0);
 assert(units::km_to_miles(0).value()==0.0);
 assert(!units::degrees_to_radians(std::numeric_limits<double>::infinity()));
 auto ordered=algorithms::sorted_copy(std::vector<int>{3,1,2,1});
 assert((ordered==std::vector<int>{1,1,2,3}));
 assert((algorithms::sorted_unique(std::vector<int>{3,1,2,1})==std::vector<int>{1,2,3}));
 assert(algorithms::count_if(ordered,[](int x){return x>1;})==2);
 matrix::Matrix<2,2,double> ma{},mb{};
 ma.at(0,0)=1; ma.at(0,1)=2; ma.at(1,0)=3; ma.at(1,1)=4;
 mb.at(0,0)=2; mb.at(0,1)=0; mb.at(1,0)=1; mb.at(1,1)=2;
 auto mc=matrix::multiply(ma,mb);
 assert(mc.at(0,0)==4 && mc.at(1,1)==8);
 assert(matrix::determinant(ma).value()==-2);
 ini::Document config;
 assert(ini::parse("[app]\\nname = SUPY\\nmode=dev\\n",config));
 assert(ini::get(config,"app","name") && *ini::get(config,"app","name")=="SUPY");
 auto old_config=config;
 assert(!ini::parse("[app]\\nkey=1\\nkey=2",config) && config==old_config);
 cli::Arguments parsed_args;
 assert(cli::parse({"run","--mode","fast","--debug","--count=3"},parsed_args));
 assert(parsed_args.positional.size()==1 && parsed_args.options.at("mode")=="fast");
 assert(parsed_args.options.at("debug")=="true" && parsed_args.options.at("count")=="3");
 assert(base64::encode({0x66,0x6f,0x6f})=="Zm9v");
 std::vector<std::uint8_t> b64decoded{0x99};
 assert(base64::decode("Zm9v",b64decoded) && b64decoded==std::vector<std::uint8_t>({0x66,0x6f,0x6f}));
 auto previous=b64decoded; assert(!base64::decode("Zh==",b64decoded) && b64decoded==previous);
 assert(crc32::checksum("123456789")==0xCBF43926u);
 auto bytes32=endian::to_big_u32(0x12345678u); assert((bytes32==std::array<std::uint8_t,4>{0x12,0x34,0x56,0x78}));
 assert(endian::from_big_u32(bytes32)==0x12345678u);
 assert(duration::seconds(3).value().count()==3000);
 assert(!duration::seconds(std::numeric_limits<std::int64_t>::max()));
 RingBuffer<int,2> ring; assert(ring.push(1) && ring.push(2) && !ring.push(3));
 assert(ring.front()==1 && ring.pop().value()==1 && ring.push(3) && ring.pop().value()==2 && ring.pop().value()==3 && ring.empty());
}
