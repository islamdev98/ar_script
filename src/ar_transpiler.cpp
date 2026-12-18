#include "ar_transpiler.h"
#include "ar_keywords.gen.h"
#include "ar_normalize.h"
#include <unordered_map>
namespace ar {
namespace {
const std::unordered_map<std::u32string, std::string> &table() {
 static const std::unordered_map<std::u32string, std::string> t = [] {
  std::unordered_map<std::u32string, std::string> out;
  for (int i=0;i<AR_KEYWORD_COUNT;++i) if (AR_KEYWORDS[i].canonical[0]) out.emplace(normalize_word(utf8_to_u32(AR_KEYWORDS[i].word)), AR_KEYWORDS[i].canonical);
  return out;
 }(); return t;
}
bool idbyte(unsigned char c) { return c>=0x80 || (c>='a'&&c<='z') || (c>='A'&&c<='Z') || (c>='0'&&c<='9') || c=='_'; }
}
TranslationResult translate_to_gdscript(const std::string &src) {
 TranslationResult r; r.source.reserve(src.size()+32);
 size_t i=0; int line=1,col=1; bool prefix=true; char quote=0; bool triple=false;
 while(i<src.size()) {
  char c=src[i];
  if(quote) {
   if(c=='\\' && i+1<src.size()) { r.source.push_back(c); r.source.push_back(src[i+1]); i+=2; col+=2; continue; }
   if(c==quote && (!triple || (i+2<src.size() && src[i+1]==quote && src[i+2]==quote))) {
    r.source.push_back(c); ++i; ++col;
    if(triple) { r.source.append(2,quote); i+=2; col+=2; }
    quote=0; triple=false; continue;
   }
   r.source.push_back(c); ++i;
   if(c=='\n') { ++line; col=1; prefix=true; } else ++col;
   continue;
  }
  if(c=='#') { while(i<src.size() && src[i]!='\n') { r.source.push_back(src[i++]); ++col; } continue; }
  if(c=='"' || c=='\'') {
   quote=c; triple=(i+2<src.size() && src[i+1]==c && src[i+2]==c);
   int n=triple?3:1; r.source.append(n,c); i+=n; col+=n; prefix=false; continue;
  }
  if(c=='\n') { r.source.push_back(c); ++i; ++line; col=1; prefix=true; continue; }
  if(!idbyte((unsigned char)c)) { r.source.push_back(c); ++i; ++col; if(c!=' '&&c!='\t'&&c!='\r') prefix=false; continue; }
  size_t start=i; while(i<src.size() && idbyte((unsigned char)src[i])) { ++i; ++col; }
  std::string token=src.substr(start,i-start);
  auto it=table().find(normalize_word(utf8_to_u32(token)));
  if(token=="اطبع") r.source+="print";
  else if(it==table().end()) r.source+=token;
  else if(token=="أو" && prefix) r.source+="elif";
  else {
   const std::string &kw=it->second;
   if(kw=="def") r.source+="func";
   else if(kw=="None") r.source+="null";
   else if(kw=="True") r.source+="true";
   else if(kw=="False") r.source+="false";
   else r.source+=kw;
  }
  prefix=false;
 }
 if(quote) r.diagnostics.push_back({line,col,"AR101","نص غير مكتمل أثناء التحويل"});
 return r;
}
}
