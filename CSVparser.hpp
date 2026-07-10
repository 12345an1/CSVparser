#pragma once
#include <string>
#include <vector>
#include <stdexcept>
#include <algorithm>
#include <sstream>
#include <iterator>
#include <fstream>
#include <memory>

namespace csv{
    // const int nops = -1;

    class Error:public std::runtime_error{
        public:
            Error(const std::string msg = "Unknown error"):std::runtime_error(std::string("CSVparser : ").append(msg)){}
    };

    class Row{
        private:
            std::vector<std::string> _headers;
            std::vector<std::string> _values;
            char _seq;

        public:
            explicit Row(const std::vector<std::string> & headers, const char seq = ','):_headers(headers),_seq(seq){}
            ~Row(){}
            Row(const Row & other):_headers(other._headers),_values(std::vector<std::string>(other._values.begin(),other._values.end())),_seq(other._seq){}

        public:
            static std::string escape(const std::string & v,char seq){
                const bool needquoted = 
                    v.find(seq) != std::string::npos ||
                    v.find('"') != std::string::npos ||
                    v.find('\n') != std::string::npos ||
                    v.find('\r') != std::string::npos;
                if(!needquoted) return v;
                std::string out;
                bool ifquoted = false;
                out.reserve(v.size()+2);
                out += '"';
                for(std::size_t i=0; i<v.length(); ++i){
                    const char c = v[i];
                    if(c == '"'){
                        if(!ifquoted) ifquoted = true;
                        else{
                            if(i+1<v.length() && v[i+1]=='"'){
                                out += "\"\"";
                                ++i;
                            }else ifquoted = false;
                        }
                    }else out += c;
                }
                out += '"';
                return out;
            }

        public:
            std::size_t size() const { return _values.size(); }

            const std::vector<std::string> & headers() const {return _headers; }

            char seq() const { return _seq; }

            const std::string & raw(std::size_t pos)const{
                if(pos >= _values.size()) throw Error("The index of Row is out of range");
                return _values[pos];
            }

            template <typename T>
            T at(std::size_t pos) const {
                T res; std::stringstream ss(raw(pos));
                ss >> res;
                if(ss.fail()) throw Error("Cannot convert value '" + raw(pos) + "'");
                return res;
            }

            template <typename T>
            T at(const std::string header) const {
                return at<T>(HeaderIndex(header));
            }

            
            std::string operator[](std::size_t pos) const {
                return raw(pos);
            }

            std::string operator[](const std::string header) const {
                return raw(HeaderIndex(header));
            }

            std::vector<std::string>::const_iterator hfind(const std::string & header) const{
                auto pos = std::find(_headers.begin(),_headers.end(),header);
                if(pos == _headers.end()){
                    throw Error("No such header: " + header);
                }
                return pos;
            }

        private:
            std::size_t HeaderIndex(const std::string & header) const {
                return static_cast<std::size_t>(hfind(header) - _headers.begin());
            }

        public:
            void push(const std::string & v) { _values.push_back(v); }

            void set(const std::string & key, const std::string & value){
                const std::size_t pos = HeaderIndex(key);
                if(pos >= _values.size()) throw Error("Row has no value for column: " + key);
                _values[pos] = value;
            }

            std::string to_str() const {
                std::string c;
                for(auto it=_values.begin(); it!=_values.end(); ++it){
                    if(it != _values.begin()) c += _seq;
                    c += escape(*it,_seq);
                }
                return c;
            }

            void assign(std::vector<std::string>::const_iterator bg, std::vector<std::string>::const_iterator ed){
                if(static_cast<std::size_t>(ed - bg) != _headers.size()) throw Error("corrupted data : wrong number of fields");
                _values.assign(bg,ed);
            }

            void assign(const std::vector<std::string> & r){
                if(r.size() != _headers.size()) throw Error("corrupted data : wrong number of fields");
                _values.assign(r.begin(),r.end());
            }

            friend std::ostream & operator<<(std::ostream & os, const Row & row){
                return os << row.to_str();
            }
    };

    template <>
    inline std::string Row::at<std::string>(std::size_t pos) const {
        return raw(pos);
    }

    template <>
    inline std::string Row::at<std::string>(const std::string header) const {
        return raw(HeaderIndex(header));
    }

    enum DataType{
        eFILE = 0,
        ePURE = 1
    };


    class ParserBase
    {
    protected:
        std::string _file;
        const DataType _type;
        std::vector<std::string> _headers;
        std::vector<std::unique_ptr<Row> > _contents;
        const char _seq;

    public:
        ParserBase(const std::string & data,const DataType = eFILE,char seq = ',');
        ParserBase(const ParserBase &) = delete;
        ParserBase & operator=(const ParserBase &) = delete;
        ParserBase(ParserBase&&) = default;

        ~ParserBase() = default;

        void sync() const;

        std::size_t rowCount() const {return _contents.size(); }

        std::size_t columnCount() const { return _headers.size(); }

        const std::string & getFileName() const { return _file; }

    private:
        std::vector<std::vector<std::string> > parseRecord(const std::vector<std::string> & records) const;

    protected:
        void parse(const std::vector<std::string> & record);

    public:
        Row & at(std::size_t pos) const;

        inline Row & operator[](std::size_t pos) const{ return at(pos); }

        bool insert(std::size_t pos, const std::vector<std::string> & row);

        bool insert(std::size_t pos, const Row & row);

        void push_back(const std::vector<std::string> & row);

        void push_back(const Row & row);

        bool deleteRow(std::size_t pos);

    };
    
}

