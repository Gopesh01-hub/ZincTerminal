#include <iostream>
#include <vector>
#include <string>
#include <cerrno>
#include <cstring>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>

namespace {
bool isDotDot(const char* n){ return n && (!std::strcmp(n,".") || !std::strcmp(n,"..")); }

int rm_file(const std::string& p, bool force){
    if (::unlink(p.c_str()) != 0) {
        if (force && (errno == ENOENT)) return 0;
        std::cerr << "rm: cannot remove '"<<p<<"': "<<std::strerror(errno)<<"\n";
        return 1;
    }
    return 0;
}

int rm_dir_recursive(const std::string& p, bool force){
    DIR* d = opendir(p.c_str());
    if (!d) {
        if (!force || errno != ENOENT)
            std::cerr<<"rm: cannot remove '"<<p<<"': "<<std::strerror(errno)<<"\n";
        return (errno==ENOENT && force)?0:1;
    }
    struct dirent* ent;
    while ((ent = readdir(d))) {
        if (isDotDot(ent->d_name)) continue;
        std::string child = p + "/" + ent->d_name;
        struct stat st{};
        if (lstat(child.c_str(), &st) != 0) {
            if (!force || errno != ENOENT)
                std::cerr<<"rm: cannot remove '"<<child<<"': "<<std::strerror(errno)<<"\n";
            continue;
        }
        if (S_ISDIR(st.st_mode)) rm_dir_recursive(child, force);
        else rm_file(child, force);
    }
    closedir(d);
    if (::rmdir(p.c_str()) != 0) {
        if (!force || errno != ENOENT)
            std::cerr<<"rm: cannot remove '"<<p<<"': "<<std::strerror(errno)<<"\n";
        return (errno==ENOENT && force)?0:1;
    }
    return 0;
}
}

namespace builtin {

// usage: rm [-r] [-f] PATH...
int rm_cmd(const std::vector<std::string>& args){
    bool rec=false, force=false;
    std::vector<std::string> paths;
    for(size_t i=1;i<args.size();++i){
        const std::string& a=args[i];
        if(!a.empty() && a[0]=='-'){
            for(size_t j=1;j<a.size();++j){
                if(a[j]=='r' || a[j]=='R') rec=true;
                else if(a[j]=='f') force=true;
                else { std::cerr<<"rm: invalid option -- '"<<a[j]<<"'\n"; return 1; }
            }
        } else paths.push_back(a);
    }
    if(paths.empty()){ std::cerr<<"rm: missing operand\n"; return 1; }

    int ec=0;
    for(const auto& p: paths){
        struct stat st{};
        if(lstat(p.c_str(), &st)!=0){
            if(force && errno==ENOENT) continue;
            std::cerr<<"rm: cannot remove '"<<p<<"': "<<std::strerror(errno)<<"\n";
            ec=1; continue;
        }
        if(S_ISDIR(st.st_mode)){
            if(!rec){ std::cerr<<"rm: cannot remove '"<<p<<"': Is a directory\n"; ec=1; continue; }
            ec |= rm_dir_recursive(p, force);
        } else {
            ec |= rm_file(p, force);
        }
    }
    return ec?1:0;
}

} // namespace builtin
