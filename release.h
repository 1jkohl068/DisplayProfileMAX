#pragma once
#include <array>
#include <string>
#include <vector>
#include <algorithm>
namespace releases {
using namespace std;
constexpr char currentVersion[] = "0.9.5";
using Version = array<int, 3>;
bool parseVersion(string s, Version &v) {
  if (!s.empty() && s.front() == 'v')
    s.erase(0, 1);
  size_t i = 0;
  for (int k = 0; k < 3; k++) {
    if (k && (i >= s.size() || s[i++] != '.'))
      return false;
    size_t start = i;
    int n = 0;
    while (i < s.size() && s[i] >= '0' && s[i] <= '9') {
      if (i - start >= 6)
        return false;
      n = n * 10 + s[i++] - '0';
    }
    if (i == start || (i - start > 1 && s[start] == '0'))
      return false;
    v[k] = n;
  }
  return i == s.size();
}
struct Release {
  string tag, digest;
  bool draft=false, beta=false;
};
// Read only direct string properties of each object. Escaped strings (release
// notes, author text, etc.) are never interpreted as asset metadata.
bool metadata(const string &json, Release &out) {
  struct Fields {
    string tag, name, digest;
  };
  vector<Fields> stack;
  auto skip = [&](size_t &i) {
    while (i < json.size() && isspace((unsigned char)json[i]))
      ++i;
  };
  auto read = [&](size_t &i) {
    auto start = ++i;
    bool escaped = false;
    while (i < json.size() && json[i] != '"') {
      if (json[i] == '\\') {
        escaped = true;
        ++i;
      }
      ++i;
    }
    if (i >= json.size())
      return string();
    auto len = i++ - start;
    return escaped ? string() : json.substr(start, len);
  };
  out = {};
  size_t i = 0;
  skip(i);
  if (i >= json.size() || json[i] != '{')
    return false;
  while (i < json.size()) {
    if (json[i] == '{') {
      if (stack.size() > 32)
        return false;
      stack.emplace_back();
      ++i;
      continue;
    }
    if (json[i] == '}') {
      if (stack.empty())
        return false;
      auto f = stack.back();
      stack.pop_back();
      ++i;
      if (stack.empty()) {
        out.tag = f.tag;
        skip(i);
        if (i != json.size())
          return false;
      }
      if (stack.size() == 1 && f.name == "DisplayProfileMAXSetup.exe" &&
          f.digest.size() == 71 && f.digest.substr(0, 7) == "sha256:" &&
          f.digest.find_first_not_of("0123456789abcdef", 7) == string::npos)
        out.digest = f.digest.substr(7);
      continue;
    }
    if (json[i] != '"') {
      ++i;
      continue;
    }
    auto key = read(i);
    skip(i);
    if (i >= json.size() || json[i] != ':')
      continue;
    ++i;
    skip(i);
    if(stack.size()==1&&(key=="draft"||key=="prerelease")){
      if(json.compare(i,4,"true")&&json.compare(i,5,"false"))return false;
      (key=="draft"?out.draft:out.beta)=json[i]=='t';
    }
    if (i >= json.size() || json[i] != '"' || stack.empty())
      continue;
    auto val = read(i);
    auto &f = stack.back();
    if (key == "tag_name")
      f.tag = val;
    if (key == "name")
      f.name = val;
    if (key == "digest")
      f.digest = val;
  }
  Version v{};
  string tag=out.tag;
  if(out.beta&&tag.size()>5&&tag.substr(tag.size()-5)=="-beta")tag.resize(tag.size()-5);
  return stack.empty() && parseVersion(tag, v);
}
// Split only at top-level boundaries. Notes may contain JSON-looking text.
inline bool selectUpdate(const string&json,Version installed,Release&best){
 best={};
 auto begin=json.find_first_not_of(" \r\t\n"),end=json.find_last_not_of(" \r\t\n");
 if(begin==string::npos||json[begin]!='['||json[end]!=']')return false;
 int depth=0;bool quote=false;size_t start=0;
 Version highest=installed;
 for(size_t i=begin+1;i<end;i++){
   char c=json[i];
   if(quote){if(c=='\\')++i;else if(c=='"')quote=false;continue;}
   if(!depth&&c!='{'&&c!=','&&!isspace((unsigned char)c))return false;
   if(c=='"'){quote=true;continue;}
   if(c=='{'&&++depth==1)start=i;
   if(c!='}'||--depth!=0)continue;
   Release r;
   if(!metadata(json.substr(start,i-start+1),r)||r.draft)continue;
   string tag=r.tag;
   if(r.beta){
     if(installed[0]>=1||tag.size()<6||tag.substr(tag.size()-5)!="-beta")continue;
     tag.resize(tag.size()-5);
   }
   Version v{};
   if(!parseVersion(tag,v)||(r.beta&&v[0]>=1))continue;
   if(v>highest||(v==highest&&best.beta&&!r.beta)){highest=v;best=r;}
 }
 return !quote&&!depth;
}
} // namespace releases
