/*
 * ex101_extensions.cpp
 *
 * 展示rapidcsv_extensions.h中所有新增功能的示例
 *
 */

#include <iostream>
#include <string>
#include <vector>
#include <regex>
#include "../src/rapidcsv_extensions.h"

using namespace std;
using namespace rapidcsv;

#ifdef RAPIDCSV_HAS_NLOHMANN_JSON
using json = nlohmann::json;
#endif

#ifdef RAPIDCSV_HAS_PUGIXML
#include <pugixml.hpp>
using namespace pugi;
#endif

int main()
{
  cout << "=== rapidcsv扩展功能示例 ===\n\n";
  
  // 创建一个示例CSV文档用于演示
  ExtendedDocument doc;
  doc.SetColumnName(0, "姓名");
  doc.SetColumnName(1, "年龄");
  doc.SetColumnName(2, "邮箱");
  doc.SetColumnName(3, "注册日期");
  doc.SetColumnName(4, "金额");
  
  doc.InsertRow(0, vector<string>{"张三", "25", "zhangsan@example.com", "2023-01-15", "100.50"});
  doc.InsertRow(1, vector<string>{"李四", "30", "lisi@example.com", "2023-02-20", "200.75"});
  doc.InsertRow(2, vector<string>{"王五", "35", "wangwu@example.com", "2023-03-25", "300.00"});
  doc.InsertRow(3, vector<string>{"赵六", "40", "zhaoliu@example.com", "2023-04-30", "400.25"});
  doc.InsertRow(4, vector<string>{"孙七", "45", "sunqi@example.com", "2023-05-05", "500.50"});
  
  cout << "原始CSV数据：\n";
  for (size_t i = 0; i < doc.GetRowCount(); ++i)
  {
    auto row = doc.GetRow<string>(i);
    for (const auto& cell : row)
    {
      cout << cell << ", ";
    }
    cout << endl;
  }
  cout << endl;
  
  // 1. CSV数据校验功能示例
  cout << "=== 1. CSV数据校验功能 ===\n";
  
  // 添加非空校验规则
  doc.AddValidationRule(ValidationRule(
    "姓名", 
    [](const string& s) { return !s.empty(); },
    ValidationErrorAction::ThrowException,
    "未知"
  ));
  
  // 添加年龄范围校验规则
  doc.AddValidationRule(ValidationRule(
    "年龄", 
    [](const string& s) { 
      try { 
        int age = stoi(s); 
        return age >= 18 && age <= 60; 
      } catch (...) { 
        return false; 
      } 
    },
    ValidationErrorAction::ReplaceWithDefault,
    "25"
  ));
  
  // 添加邮箱格式校验规则
  regex emailRegex(R"(^[a-zA-Z0-9._%+-]+@[a-zA-Z0-9.-]+\.[a-zA-Z]{2,}$)");
  doc.AddValidationRule(ValidationRule(
    "邮箱", 
    [&emailRegex](const string& s) { 
      return regex_match(s, emailRegex); 
    },
    ValidationErrorAction::LogError
  ));
  
  // 验证数据
  ValidationResult result = doc.Validate();
  if (result.IsValid)
  {
    cout << "数据验证通过！\n";
  }
  else
  {
    cout << "数据验证失败，发现以下错误：\n";
    for (const auto& error : result.Errors)
    {
      cout << "- " << error << endl;
    }
  }
  cout << endl;
  
  // 2. 数据转换与清洗功能示例
  cout << "=== 2. 数据转换与清洗功能 ===\n";
  
  // 将姓名转换为大写
  doc.ApplyTransform("姓名", ExtendedDocument::ToUpper);
  
  // 清除金额字段的空白字符
  doc.ApplyTransform("金额", ExtendedDocument::RemoveWhitespace);
  
  // 将金额单位从元转换为角（乘以10）
  doc.ApplyTransform("金额", [](const string& s) { 
    return ExtendedDocument::ConvertUnits(s, 10.0); 
  });
  
  cout << "转换后的数据：\n";
  for (size_t i = 0; i < doc.GetRowCount(); ++i)
  {
    auto row = doc.GetRow<string>(i);
    for (const auto& cell : row)
    {
      cout << cell << ", ";
    }
    cout << endl;
  }
  cout << endl;
  
  // 3. CSV与JSON互转示例
  cout << "=== 3. CSV与JSON互转 ===\n";
  
  #ifdef RAPIDCSV_HAS_NLOHMANN_JSON
  // CSV转JSON
  json jsonData = doc.ToJson();
  cout << "CSV转换为JSON：\n" << jsonData.dump(2) << endl;
  
  // JSON转CSV
  ExtendedDocument docFromJson = ExtendedDocument::FromJson(jsonData);
  cout << "JSON转换为CSV：\n";
  for (size_t i = 0; i < docFromJson.GetRowCount(); ++i)
  {
    auto row = docFromJson.GetRow<string>(i);
    for (const auto& cell : row)
    {
      cout << cell << ", ";
    }
    cout << endl;
  }
  cout << endl;
  #else
  cout << "JSON转换功能不可用，请安装nlohmann/json库并定义RAPIDCSV_HAS_NLOHMANN_JSON\n\n";
  #endif
  
  // 4. CSV与XML互转示例
  cout << "=== 4. CSV与XML互转 ===\n";
  
  #ifdef RAPIDCSV_HAS_PUGIXML
  // CSV转XML
  xml_document xmlDoc;
  xml_node root = doc.ToXml(xmlDoc);
  
  std::stringstream ss;
  xmlDoc.save(ss);
  cout << "CSV转换为XML：\n" << ss.str() << endl;
  
  // XML转CSV
  ExtendedDocument docFromXml = ExtendedDocument::FromXml(root);
  cout << "XML转换为CSV：\n";
  for (size_t i = 0; i < docFromXml.GetRowCount(); ++i)
  {
    auto row = docFromXml.GetRow<string>(i);
    for (const auto& cell : row)
    {
      cout << cell << ", ";
    }
    cout << endl;
  }
  cout << endl;
  #else
  cout << "XML转换功能不可用，请安装pugixml库并定义RAPIDCSV_HAS_PUGIXML\n\n";
  #endif
  
  // 5. CSV数据合并示例
  cout << "=== 5. CSV数据合并 ===\n";
  
  // 创建另一个CSV文档用于合并
  ExtendedDocument doc2;
  doc2.SetColumnName(0, "姓名");
  doc2.SetColumnName(1, "年龄");
  doc2.SetColumnName(2, "邮箱");
  doc2.SetColumnName(3, "注册日期");
  doc2.SetColumnName(4, "金额");
  
  doc2.InsertRow(0, vector<string>{"周八", "50", "zhouba@example.com", "2023-06-10", "600.75"});
  doc2.InsertRow(1, vector<string>{"吴九", "55", "wujiu@example.com", "2023-07-15", "700.00"});
  
  // 按行合并
  ExtendedDocument mergedDoc = ExtendedDocument::Merge(vector<ExtendedDocument>{doc, doc2}, MergeMode::MergeByRows);
  cout << "按行合并后的CSV：\n";
  for (size_t i = 0; i < mergedDoc.GetRowCount(); ++i)
  {
    auto row = mergedDoc.GetRow<string>(i);
    for (const auto& cell : row)
    {
      cout << cell << ", ";
    }
    cout << endl;
  }
  cout << endl;
  
  // 6. CSV数据拆分示例
  cout << "=== 6. CSV数据拆分 ===\n";
  
  // 按行数拆分（每3行一个文件）
  vector<ExtendedDocument> splitDocs = mergedDoc.Split(SplitOptions(3));
  cout << "按行数拆分为 " << splitDocs.size() << " 个文档：\n";
  for (size_t i = 0; i < splitDocs.size(); ++i)
  {
    cout << "拆分文档 " << i + 1 << ":\n";
    for (size_t j = 0; j < splitDocs[i].GetRowCount(); ++j)
    {
      auto row = splitDocs[i].GetRow<string>(j);
      for (const auto& cell : row)
      {
        cout << cell << ", ";
      }
      cout << endl;
    }
    cout << endl;
  }
  
  // 7. 大数据量CSV处理示例
  cout << "=== 7. 大数据量CSV处理 ===\n";
  
  // 保存大数据量文件示例
  cout << "保存大数据量CSV文件...\n";
  mergedDoc.SaveLargeFile("large_data.csv", 1024); // 每1KB分块写入
  cout << "大数据量CSV文件保存完成！\n";
  
  // 加载大数据量文件示例
  cout << "加载大数据量CSV文件...\n";
  ExtendedDocument largeDoc = ExtendedDocument::LoadLargeFile("large_data.csv", LabelParams(), SeparatorParams(), ConverterParams(), LineReaderParams(), 1024); // 每1KB分块读取
  cout << "大数据量CSV文件加载完成，共有 " << largeDoc.GetRowCount() << " 行数据！\n";
  
  cout << endl << "=== 所有示例演示完成 ===" << endl;
  
  return 0;
}
