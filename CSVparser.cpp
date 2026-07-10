#include "CSVparser.hpp"
#include <fstream>
#include <sstream>

namespace csv{

    namespace{
    std::vector<std::string> readLogicalRecords(std::istream & in){
        std::vector<std::string> record;
        std::string line, item;
        bool ifquoted = false;

        while(std::getline(in,line)){
            if(!(line.empty()) && line.back()=='\r') line.pop_back();

            for(char c:line){
                if(c == '"') ifquoted = !ifquoted;
                item += c;
            }

            if(ifquoted) item += '\n';
            else{
                if(!line.empty()) record.push_back(item);
                item.clear();
            }
        }

        if(ifquoted) throw Error("unterminated quoted field at end of input");

        return record;
    }
    }

    ParserBase::ParserBase(const std::string & data, const DataType type, char seq):
    _type(type),_seq(seq){
        std::vector<std::string> record;

        if(type == eFILE){
            _file = data;
            std::ifstream ifile(_file.c_str(), std::ios::in | std::ios::binary);

            if(!ifile.is_open()) throw Error(std::string("Failed to open ").append(_file));

            record = readLogicalRecords(ifile);

            if(record.empty()) throw Error(std::string("No data in ").append(_file));

        }else{
            std::istringstream stream(data);
            record = readLogicalRecords(stream);

            if(record.empty()) throw Error("No data in pure content");
        }

        parse(record);
    }

    

    std::vector<std::vector<std::string> > ParserBase::parseRecord(const std::vector<std::string> & record) const{
        std::vector<std::vector<std::string> > v;
        std::vector<std::string> line;
        std::string item;
        bool ifquoted = false;

        for(const auto & rec : record){
            ifquoted = false;
            for(std::size_t i=0; i<rec.size(); ++i){
                const char c = rec[i];
                if(c == '"'){
                    if(!ifquoted) ifquoted = true;
                    else{
                        if(i+1<rec.size() && rec[i+1]=='"'){
                            item += '"';
                            ++i;
                        }else ifquoted = false;
                    } 
                }else if(c == _seq){
                    if(!ifquoted){
                        line.push_back(item);
                        item.clear();
                    }else item += c;
                }else item += c;
            }
            line.push_back(item);
            v.push_back(std::move(line));
            line.clear();
            item.clear();
        }

        return v;
    }

    void ParserBase::parse(const std::vector<std::string> & record){
        const auto v = parseRecord(record);

        _headers = v[0];

        for(auto it=v.begin()+1; it!=v.end(); ++it){
            if(it->size() != _headers.size()) throw Error("corrupted data at record "
                            + std::to_string(static_cast<std::size_t>(it - v.begin()) + 1)
                            + " (got " + std::to_string(it->size())
                            + " fields, expected " + std::to_string(_headers.size()) + ")");
            std::unique_ptr<Row> row(new Row(_headers,_seq));
            row->assign(*it);
            _contents.push_back(std::move(row));
        }
    }

    void ParserBase::sync() const{
        if(_type != eFILE) return;

        std::fstream f(_file,std::ios::out | std::ios::trunc | std::ios::binary);
        if(!f.is_open()) throw Error(std::string("Failed to open ").append(_file).append(" for writing"));

        std::size_t i = 1;
        for(auto it=_headers.begin(); it!= _headers.end(); ++it,++i){
            f << Row::escape(*it,_seq) << (i<_headers.size()?_seq:'\n');
        }

        for(const auto & it : _contents){
            f << *it << std::endl;
        }
    }

    Row & ParserBase::at(std::size_t pos) const {
        if(pos < _contents.size()){
            return *(_contents[pos]);
        }else{
            throw Error("The line index is out of range");
        }
    }

    bool ParserBase::insert(std::size_t pos, const std::vector<std::string> & row){
        if(row.size() != _headers.size()) return false;
        if(pos >= _contents.size()) return false;

        std::unique_ptr<Row> r(new Row(_headers,_seq));
        r->assign(row);
        
        _contents.insert(_contents.begin()+pos,std::move(r));

        return true;
    }

    bool ParserBase::insert(std::size_t pos, const Row & row){
        if(pos >= _contents.size()) return false;
        if(row.size() != _headers.size()) return false;

        _contents.insert(_contents.begin()+pos,std::unique_ptr<Row>(new Row(row)));
        return true;
    }

    void ParserBase::push_back(const std::vector<std::string> & row){
        std::unique_ptr<Row> r(new Row(_headers,_seq));
        r->assign(row);

        _contents.push_back(std::move(r));

    }

    void ParserBase::push_back(const Row & row){
        if(row.size() != _headers.size()) throw Error("corrupted data : wrong number of fields");
        _contents.push_back(std::unique_ptr<Row>(new Row(row)));
    }

    bool ParserBase::deleteRow(std::size_t pos){
        if(pos >= _contents.size()) return false;

        _contents.erase(_contents.begin()+pos);
        return true;        
    }
}
