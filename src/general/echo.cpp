// ── src/general/echo.cpp ─────────────────────────────────────────────
#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cerrno>
#include <cstring>

namespace
{

    /*---------------- helper: back-slash unescape ------------------------*/
    std::string unescape(const std::string &s)
    {
        std::string out;
        out.reserve(s.size());
        for (size_t i = 0; i < s.size(); ++i)
        {
            if (s[i] != '\\')
            {
                out += s[i];
                continue;
            }
            if (i + 1 >= s.size())
            {
                out += '\\';
                break;
            }
            char c = s[++i];
            switch (c)
            {
            case 'n':
                out += '\n';
                break;
            case 't':
                out += '\t';
                break;
            case 'r':
                out += '\r';
                break;
            case '\\':
                out += '\\';
                break;
            case '\"':
                out += '\"';
                break;
            default:
                out += '\\';
                out += c;
                break; // keep unknown escapes
            }
        }
        return out;
    }

    /*---------------- helper: detect inline redirection ------------------*/
    struct Redir
    {
        bool active = false;
        bool append = false;
        std::string path;
    };

    bool parse_inline_redir(const std::string &tok, Redir &r)
    {
        if (tok.rfind(">>", 0) == 0 && tok.size() > 2)
        { // starts with ">>"
            r.active = true;
            r.append = true;
            r.path = tok.substr(2);
            return true;
        }
        if (tok.size() > 1 && tok[0] == '>')
        { // starts with ">"
            r.active = true;
            r.append = false;
            r.path = tok.substr(1);
            return true;
        }
        return false;
    }

} // anonymous namespace

/*=====================================================================*/
/*                           builtin::echo                             */
/*=====================================================================*/
namespace builtin
{

    int echo_cmd(const std::vector<std::string> &argv)
    {
        bool no_newline = false;
        bool interpret = false;
        std::vector<std::string> words;
        Redir redir;

        /*------------- scan argv for options, words, redirection ----------*/
        for (size_t i = 1; i < argv.size(); ++i)
        {
            const std::string &tok = argv[i];

            // explicit 2-token form:  > file   or   >> file
            if ((tok == ">" || tok == ">>") && i + 1 < argv.size())
            {
                redir.active = true;
                redir.append = (tok == ">>");
                redir.path = argv[++i];
                continue;
            }

            // inline form:  >file   or   >>file
            if (parse_inline_redir(tok, redir))
                continue;

            // options
            if (tok == "-n")
            {
                no_newline = true;
                continue;
            }
            if (tok == "-e")
            {
                interpret = true;
                continue;
            }

            // unknown option before any word -> error
            if (tok.size() > 1 && tok[0] == '-' && words.empty())
            {
                std::cerr << "echo: invalid option '" << tok << "'\n";
                return 1;
            }
            words.push_back(tok);
        }

        /*------------- choose output destination --------------------------*/
        std::ostream *outp = &std::cout;
        std::ofstream file;
        if (redir.active)
        {
            std::ios_base::openmode mode = std::ios::out;
            mode |= redir.append ? std::ios::app : std::ios::trunc;
            file.open(redir.path, mode);
            if (!file)
            {
                std::cerr << "echo: " << redir.path << ": "
                          << std::strerror(errno) << "\n";
                return 1;
            }
            outp = &file;
        }

        /*------------- print words ----------------------------------------*/
        for (size_t i = 0; i < words.size(); ++i)
        {
            const std::string &w = interpret ? unescape(words[i]) : words[i];
            *outp << w;
            if (i + 1 < words.size())
                *outp << ' ';
        }
        if (!no_newline)
            *outp << '\n';

        return 0;
    }

} // namespace builtin
