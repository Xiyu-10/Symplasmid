#pragma once

#include "json.hpp"
#include "symplasmid/utils.hpp"
#include "traits.hpp"
#include <functional>
#include <memory>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace symplasmid {

template <typename F, std::size_t... I>
Value invoke_impl(const F &f, const std::vector<Value> &args,
                  std::index_sequence<I...>) {
  using traits = symplasmid::function_traits<std::decay_t<F>>;
  using ret = typename traits::return_type;
  using args_tuple = typename traits::args_tuple;

  auto call = [&]() {
    return f(
        js_traits<std::decay_t<std::tuple_element_t<I, args_tuple>>>::fromValue(
            args[I])...);
  };

  if constexpr (std::is_void_v<ret>) {
    call();
    return Value();
  } else {
    return js_traits<std::decay_t<ret>>::toValue(call());
  }
}

template <typename F>
std::function<Value(std::vector<Value>)> makeInvoker(F &&f) {
  using traits = function_traits<std::decay_t<F>>;
  auto fn = std::make_shared<std::decay_t<F>>(std::forward<F>(f));
  return [fn](std::vector<Value> args) -> Value {
    return invoke_impl(*fn, args, std::make_index_sequence<traits::arity>{});
  };
}

class Registry {
public:
  template <typename F> void bind(const std::string &name, F &&f) {
    handlers_[name] = makeInvoker(std::forward<F>(f));
    auto funcWithNamespace = string_utils::split(name, "::");
    std::string stack = "window";
    if (funcWithNamespace.size() > 1) {
      std::string ns = "[";
      for (auto it = funcWithNamespace.begin();
           it != funcWithNamespace.end() - 1; ++it) {
        stack += "[\"" + *it + "\"]";
        ns += "\"" + *it + "\",";
      }
      ns += "]";
      namespaces_.insert(ns);
    }
    std::string varName = stack + "[\"" + funcWithNamespace.back() + "\"]";
    preloadScript_ += varName +
                      R"(=function(...args){return window.symplasmid.call(")" +
                      name + R"(",args);};)";
    preloadScript_ +=
        varName + ".toString=()=>\"function () { [native code] }\";";
  }

  Value call(const std::string &name, const std::vector<Value> &args) const {
    auto it = handlers_.find(name);
    if (it == handlers_.end())
      return Value();
    return it->second(args);
  }

  std::string getPreloadScript() {
    std::string s =
        R"(let nextId=0;var symplasmid;(d=>{function o(n){let e=globalThis;for(const a of n)e[a]||(e[a]={}),e=e[a]}d.ensureNamespace=o;function w(n,e){return new Promise((a,i)=>{let r=nextId++,t=s=>{s.data.id==r&&(s.data.error?i(s.data.error):a(s.data.retValue),window.chrome.webview.removeEventListener("message",t))};window.chrome.webview.addEventListener("message",t),window.chrome.webview.postMessage({type:"call",name:n,args:e,id:r})})}d.call=w})(symplasmid||={}),window.symplasmid=symplasmid;)";
    for (std::string ns : namespaces_) {
      s += "ensureNamespace(" + ns + ");";
    }
    s += preloadScript_;
    return s;
  }

private:
  std::unordered_map<std::string, std::function<Value(std::vector<Value>)>>
      handlers_;
  std::string preloadScript_ = "";
  std::set<std::string> namespaces_ = {};
};

#define BIND_FN(reg, fn) (reg).bind(#fn, fn)
#define BIND_NAMED(reg, name, fn) (reg).bind(name, fn)
} // namespace symplasmid