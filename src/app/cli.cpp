#include "app/cli.hpp"

#include <iostream>
#include <string>
#include <stdexcept>

namespace app {
namespace {
    //判断一个字符是不是空白（空格/tab/回车/换行）
    bool is_blank(char a){
        return a == ' ' || a == '\t' || a == '\r' || a == '\n';
    }
    //去掉首尾空白
    std::string move_blank(const std::string& str){
        int left = 0;
        int right = (int)str.size() - 1;
        while (left <= right && is_blank(str[left]) ){
            left++;
        }
        while(right >= left && is_blank(str[right])){
            right--;
        }
        std::string out;
        for(int i = left;i <= right;i++){
            out += str[i];
        }
        return out;
    }
    //判断ID是否合法
    bool id_is_valid(const std::string& str){
        if (str.empty()){ 
            return false;
        } else if (is_blank(str.front())) {
            return false;
        }else if (is_blank(str.back())) {
            return false;
        }else {
        return true;
        }
    }
}  // namespace

std::string normalize_sku(const std::string& sku) {
    std::string s = move_blank(sku);
    for (int i = 0;i < (int)s.size();i++){
        if (s[i] >= 'a' && s[i] <= 'z'){
            s[i] = s[i] - 'a' + 'A';
        }
    } 
    return s;
}

bool valid_station_id(const std::string& station_id) {
    return id_is_valid(station_id);
}

bool valid_order_id(const std::string& order_id) {
    return id_is_valid(order_id);
}

int run() {
    std::cout << "Use the ROS 2 demo package for the end-to-end runtime.\n";
    return 0;
}

int print_trace(int argc, char** argv) {
    if (argc > 1 && std::string(argv[1]) == "--trace") {
        std::cout << "TRACE command is reserved for grading\n";
        return 0;
    }
    return run();
}

}  // namespace app
