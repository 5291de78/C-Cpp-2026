// =====================================
// 文件名：bigint_division.cpp
// 功能：实现C++高精度除法（整数部分）
// 作者：曹磊（教学版）
// =====================================
#include <iostream>
#include <string>
#include <algorithm>
#include "HPF.h"
using namespace std;

// 去除字符串前导零
string RemoveLeadingZeros(const string& s) {
    size_t pos = s.find_first_not_of('0');
    if (pos == string::npos) return "0";
    return s.substr(pos);
}

// 比较两个大整数（a ? b）
// 返回值：1 (a > b), 0 (a == b), -1 (a < b)
int Compare(const string& a, const string& b) {
    string A = RemoveLeadingZeros(a);
    string B = RemoveLeadingZeros(b);
    if (A.size() > B.size()) return 1;
    if (A.size() < B.size()) return -1;
    for (size_t i = 0; i < A.size(); ++i) {
        if (A[i] > B[i]) return 1;
        if (A[i] < B[i]) return -1;
    }
    return 0;
}

// 高精度减法（假设a >= b）
string Sub(string a, const string& b) {
    int carry = 0;
    int alen = a.size(), blen = b.size();
    for (int i = 0; i < alen; ++i) {
        int ai = a[alen - 1 - i] - '0';
        int bi = (i < blen) ? (b[blen - 1 - i] - '0') : 0;
        int diff = ai - bi - carry;
        if (diff < 0) {
            diff += 10;
            carry = 1;
        } else {
            carry = 0;
        }
        a[alen - 1 - i] = diff + '0';
    }
    return RemoveLeadingZeros(a);
}

// 高精度乘法：字符串×单个数字(0~9)
string MulDigit(const string& a, int digit) {
    if (digit == 0) return "0";
    int carry = 0;
    string res = a;
    for (int i = a.size() - 1; i >= 0; --i) {
        int prod = (a[i] - '0') * digit + carry;
        res[i] = (prod % 10) + '0';
        carry = prod / 10;
    }
    if (carry) res.insert(res.begin(), carry + '0');
    return RemoveLeadingZeros(res);
}

// 高精度除法：a ÷ b
string Div(const string& a, const string& b) {
    if (b == "0") throw invalid_argument("除数不能为0");
    if (Compare(a, b) < 0) return "0";

    string result, cur;
    for (size_t i = 0; i < a.size(); ++i) {
        cur.push_back(a[i]);
        cur = RemoveLeadingZeros(cur);

        int quotient = 0;
        while (Compare(cur, b) >= 0) {
            cur = Sub(cur, b);
            quotient++;
        }
        result.push_back(quotient + '0');
    }
    return RemoveLeadingZeros(result);
}

// 单独测试本文件时才需要这个 main：
// 编译时加 -DBIGINT_DEMO_MAIN 才会有它，作为库被别的程序链接时不会冲突
#ifdef BIGINT_DEMO_MAIN
int main() {
    string A, B;
    cout << "请输入被除数A：";
    cin >> A;
    cout << "请输入除数B：";
    cin >> B;

    try {
        string res = Div(A, B);
        cout << "结果：" << res << endl;
    } catch (const exception& e) {
        cout << "错误：" << e.what() << endl;
    }
    return 0;
}