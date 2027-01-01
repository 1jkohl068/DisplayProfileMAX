#pragma once
#include <array>
#include <string>
#include <vector>
#include <algorithm>
namespace releases {
using namespace std;
constexpr char currentVersion[] = "1.0.0-rc.4";
// Stable sorts after every release candidate of the same version.
using Version = array<int, 4>;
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
  v[3]=0;
  if(i==s.size())return true;
  if(s.compare(i,4,"-rc.")!=0)return false;
  i+=4;
  if(i==s.size()||s[i]=='0'||s.size()-i>5)return false;
  int rc=0;
  for(;i<s.size();i++){
    if(s[i]<'0'||s[i]>'9')return false;
    rc=rc*10+s[i]-'0';
  }
  if(rc>65535)return false;
  v[3]=rc-65536;
  return true;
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
 // RC4 is the one-time bridge. Retire RC1-4 once on the beta track.
 const Version bridge{1,0,0,4-65536};
 const Version floor{0,10,0,0};
 bool migrating=installed==bridge;
 Version highest=migrating?Version{0,9,999999,0}:installed;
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
   bool betaTag=tag.size()>5&&tag.substr(tag.size()-5)=="-beta";
   if(betaTag)tag.resize(tag.size()-5);
   Version v{};
   if(!parseVersion(tag,v))continue;
   if(betaTag&&(v[0]>=1||v[3]))continue;
   if(r.beta!=(betaTag||v[3]<0))continue;
   if(r.beta&&installed[0]>=1&&!installed[3])continue;
   if((migrating||(installed[0]==0&&installed>=floor))&&v[3]&&v<=bridge)continue;
   if(migrating&&v[0]==0&&(!betaTag||v<floor))continue;
   if(v[3]&&installed[3]&&!equal(v.begin(),v.begin()+3,installed.begin()))continue;
   if(v>highest||(v==highest&&best.beta&&!r.beta)){highest=v;best=r;}
 }
 return !quote&&!depth;
}
} // namespace releases
