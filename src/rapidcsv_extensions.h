/*
 * rapidcsv_extensions.h
 *
 * 扩展rapidcsv库的功能，包括数据校验、合并拆分、数据清洗、格式转换和大数据优化
 *
 */

#pragma once

#include "rapidcsv.h"
#include <functional>
#include <regex>
#include <vector>
#include <map>
#include <memory>
#include <future>
#include <fstream>
#include <sstream>
#include <thread>
#include <chrono>

// 检查并引入第三方库支持

// 检查nlohmann/json库
#ifdef RAPIDCSV_HAS_NLOHMANN_JSON
#include <nlohmann/json.hpp>
#else
#warning "nlohmann/json library not found. JSON conversion functionality will be disabled."
#endif

// 检查pugixml库
#ifdef RAPIDCSV_HAS_PUGIXML
#include <pugixml.hpp>
#else
#warning "pugixml library not found. XML conversion functionality will be disabled."
#endif

// 检查OpenMP支持
#ifdef _OPENMP
#include <omp.h>
#else
#warning "OpenMP not supported. Parallel processing functionality will be disabled."
#endif

namespace rapidcsv
{
  // 数据校验相关枚举和结构体
  enum class ValidationErrorAction
  {
    ThrowException,
    LogError,
    ReplaceWithDefault
  };

  struct ValidationRule
  {
    using ValidatorFunc = std::function<bool(const std::string&)>;
    using ErrorHandlerFunc = std::function<std::string(const std::string&)>;

    std::string ColumnName;
    ValidatorFunc Validator;
    ValidationErrorAction ErrorAction;
    std::string DefaultValue;
    ErrorHandlerFunc CustomErrorHandler;

    ValidationRule(const std::string& pColumnName, ValidatorFunc pValidator, 
                   ValidationErrorAction pErrorAction = ValidationErrorAction::ThrowException, 
                   const std::string& pDefaultValue = "", 
                   ErrorHandlerFunc pCustomErrorHandler = nullptr)
      : ColumnName(pColumnName), Validator(pValidator), ErrorAction(pErrorAction), 
        DefaultValue(pDefaultValue), CustomErrorHandler(pCustomErrorHandler)
    {}
  };

  struct ValidationResult
  {
    bool IsValid;
    std::vector<std::string> Errors;
  };

  // 数据合并选项
  enum class MergeMode
  {
    MergeByRows,
    MergeByColumns
  };

  // 数据拆分选项
  struct SplitOptions
  {
    enum class SplitMode
    {
      SplitByRowCount,
      SplitByColumnCount,
      SplitByFieldValue
    };

    SplitMode Mode;
    size_t SplitCount;
    std::string FieldName;
    std::vector<std::string> FieldValues;

    // 按行数拆分
    SplitOptions(size_t pRowCount) 
      : Mode(SplitMode::SplitByRowCount), SplitCount(pRowCount) {}
    
    // 按列数拆分
    SplitOptions(size_t pColumnCount, bool /* unused to differentiate */) 
      : Mode(SplitMode::SplitByColumnCount), SplitCount(pColumnCount) {}
    
    // 按字段值拆分
    SplitOptions(const std::string& pFieldName, const std::vector<std::string>& pFieldValues) 
      : Mode(SplitMode::SplitByFieldValue), FieldName(pFieldName), FieldValues(pFieldValues) {}
  };

  // 数据转换函数类型
  using TransformFunc = std::function<std::string(const std::string&)>;

  // 扩展的Document类，包含所有新功能
  class ExtendedDocument : public Document
  {
  public:
    // 继承基类的构造函数
    using Document::Document;

    // 数据校验功能
    void AddValidationRule(const ValidationRule& pRule);
    ValidationResult Validate() const;
    void ValidateAndFix();

    // 数据合并功能
    static ExtendedDocument Merge(const std::vector<ExtendedDocument>& pDocuments, MergeMode pMode);
    static ExtendedDocument Merge(const std::vector<std::string>& pFilePaths, MergeMode pMode);

    // 数据拆分功能
    std::vector<ExtendedDocument> Split(const SplitOptions& pOptions) const;
    void SplitToFiles(const SplitOptions& pOptions, const std::string& pOutputPathPattern) const;

    // 数据转换与清洗功能
    void ApplyTransform(const std::string& pColumnName, TransformFunc pTransform);
    void ApplyTransform(size_t pColumnIdx, TransformFunc pTransform);
    void ApplyTransformToAll(TransformFunc pTransform);
    
    // 预定义的转换函数
    static std::string Trim(const std::string& pStr);
    static std::string ToUpper(const std::string& pStr);
    static std::string ToLower(const std::string& pStr);
    static std::string RemoveWhitespace(const std::string& pStr);
    static std::string FormatDate(const std::string& pStr, const std::string& pInputFormat, const std::string& pOutputFormat);
    static std::string ConvertUnits(const std::string& pStr, double pConversionFactor);

    // CSV与其他格式互转
    #ifdef RAPIDCSV_HAS_NLOHMANN_JSON
    nlohmann::json ToJson() const;
    static ExtendedDocument FromJson(const nlohmann::json& pJson, const LabelParams& pLabelParams = LabelParams());
    #else
    void* ToJson() const;
    static ExtendedDocument FromJson(const void* pJson, const LabelParams& pLabelParams = LabelParams());
    #endif
    
    #ifdef RAPIDCSV_HAS_PUGIXML
    pugi::xml_node ToXml(pugi::xml_document& pDoc) const;
    static ExtendedDocument FromXml(const pugi::xml_node& pNode, const LabelParams& pLabelParams = LabelParams());
    #else
    void* ToXml(void* pDoc) const;
    static ExtendedDocument FromXml(const void* pElement, const LabelParams& pLabelParams = LabelParams());
    #endif
    
    // 大数据量处理优化
    static ExtendedDocument LoadLargeFile(const std::string& pPath, 
                                          const LabelParams& pLabelParams = LabelParams(),
                                          const SeparatorParams& pSeparatorParams = SeparatorParams(),
                                          const ConverterParams& pConverterParams = ConverterParams(),
                                          const LineReaderParams& pLineReaderParams = LineReaderParams(),
                                          size_t pChunkSize = 1024 * 1024);
    
    void SaveLargeFile(const std::string& pPath, size_t pChunkSize = 1024 * 1024) const;
    
  private:
    std::vector<ValidationRule> mValidationRules;
    
    // 辅助函数
    void ValidateCell(const std::string& pColumnName, size_t pRowIdx, const ValidationRule& pRule, ValidationResult& pResult) const;
    std::string FixCell(const std::string& pColumnName, size_t pRowIdx, const ValidationRule& pRule) const;
    
    // 大数据处理辅助函数
    void ReadCsvChunk(std::istream& pStream, size_t pChunkSize, std::vector<std::vector<std::string>>& pData) const;
  };

  // 实现数据校验功能
  void ExtendedDocument::AddValidationRule(const ValidationRule& pRule)
  {
    mValidationRules.push_back(pRule);
  }

  void ExtendedDocument::ValidateCell(const std::string& pColumnName, size_t pRowIdx, const ValidationRule& pRule, ValidationResult& pResult) const
  {
    try
    {
      std::string cellValue = GetCell<std::string>(pColumnName, pRowIdx);
      if (!pRule.Validator(cellValue))
      {
        std::string errorMsg = "Validation failed for column '" + pColumnName + "' at row " + std::to_string(pRowIdx) + ": '" + cellValue + "'";
        pResult.Errors.push_back(errorMsg);
        pResult.IsValid = false;
      }
    }
    catch (const std::exception& e)
    {
      std::string errorMsg = "Error accessing cell for column '" + pColumnName + "' at row " + std::to_string(pRowIdx) + ": " + e.what();
      pResult.Errors.push_back(errorMsg);
      pResult.IsValid = false;
    }
  }

  ValidationResult ExtendedDocument::Validate() const
  {
    ValidationResult result { true, {} };
    
    for (const auto& rule : mValidationRules)
    {
      int columnIdx = GetColumnIdx(rule.ColumnName);
      if (columnIdx < 0)
      {
        result.Errors.push_back("Validation rule references non-existent column: '" + rule.ColumnName + "'");
        result.IsValid = false;
        continue;
      }
      
      size_t rowCount = GetRowCount();
      for (size_t i = 0; i < rowCount; ++i)
      {
        ValidateCell(rule.ColumnName, i, rule, result);
      }
    }
    
    return result;
  }

  std::string ExtendedDocument::FixCell(const std::string& pColumnName, size_t pRowIdx, const ValidationRule& pRule) const
  {
    std::string cellValue = GetCell<std::string>(pColumnName, pRowIdx);
    
    if (pRule.CustomErrorHandler)
    {
      return pRule.CustomErrorHandler(cellValue);
    }
    
    return pRule.DefaultValue;
  }

  void ExtendedDocument::ValidateAndFix()
  {
    for (const auto& rule : mValidationRules)
    {
      int columnIdx = GetColumnIdx(rule.ColumnName);
      if (columnIdx < 0)
      {
        continue; // 跳过不存在的列
      }
      
      size_t rowCount = GetRowCount();
      for (size_t i = 0; i < rowCount; ++i)
      {
        try
        {
          std::string cellValue = GetCell<std::string>(rule.ColumnName, i);
          if (!rule.Validator(cellValue))
          {
            switch (rule.ErrorAction)
            {
              case ValidationErrorAction::ThrowException:
                throw std::runtime_error("Validation failed for column '" + rule.ColumnName + "' at row " + std::to_string(i) + ": '" + cellValue + "'");
              case ValidationErrorAction::LogError:
                std::cerr << "Validation warning for column '" + rule.ColumnName + "' at row " + std::to_string(i) + ": '" + cellValue + "'" << std::endl;
                break;
              case ValidationErrorAction::ReplaceWithDefault:
                SetCell(rule.ColumnName, i, FixCell(rule.ColumnName, i, rule));
                break;
            }
          }
        }
        catch (const std::exception& e)
        {
          std::cerr << "Error processing cell for column '" + rule.ColumnName + "' at row " + std::to_string(i) + ": " + e.what() << std::endl;
        }
      }
    }
  }

  // 实现数据合并功能
  ExtendedDocument ExtendedDocument::Merge(const std::vector<ExtendedDocument>& pDocuments, MergeMode pMode)
  {
    if (pDocuments.empty())
    {
      return ExtendedDocument();
    }
    
    ExtendedDocument mergedDoc = pDocuments[0];
    
    for (size_t i = 1; i < pDocuments.size(); ++i)
    {
      const ExtendedDocument& doc = pDocuments[i];
      
      if (pMode == MergeMode::MergeByRows)
      {
        // 按行合并
        size_t rowCount = doc.GetRowCount();
        size_t colCount = doc.GetColumnCount();
        
        // 确保列名一致
        auto mergedCols = mergedDoc.GetColumnNames();
        auto docCols = doc.GetColumnNames();
        if (mergedCols != docCols)
        {
          throw std::runtime_error("Cannot merge documents with different column names");
        }
        
        // 添加数据行
        for (size_t row = 0; row < rowCount; ++row)
        {
          std::vector<std::string> rowData = doc.GetRow<std::string>(row);
          mergedDoc.InsertRow(mergedDoc.GetRowCount(), rowData);
        }
      }
      else if (pMode == MergeMode::MergeByColumns)
      {
        // 按列合并
        size_t rowCount = doc.GetRowCount();
        auto docCols = doc.GetColumnNames();
        
        // 确保行数一致
        if (mergedDoc.GetRowCount() != rowCount)
        {
          throw std::runtime_error("Cannot merge documents with different row counts");
        }
        
        // 添加数据列
        for (const auto& colName : docCols)
        {
          std::vector<std::string> colData = doc.GetColumn<std::string>(colName);
          mergedDoc.InsertColumn(mergedDoc.GetColumnCount(), colData, colName);
        }
      }
    }
    
    return mergedDoc;
  }

  ExtendedDocument ExtendedDocument::Merge(const std::vector<std::string>& pFilePaths, MergeMode pMode)
  {
    std::vector<ExtendedDocument> documents;
    for (const auto& path : pFilePaths)
    {
      documents.emplace_back(path);
    }
    
    return Merge(documents, pMode);
  }

  // 实现数据拆分功能
  std::vector<ExtendedDocument> ExtendedDocument::Split(const SplitOptions& pOptions) const
  {
    std::vector<ExtendedDocument> result;
    
    switch (pOptions.Mode)
    {
      case SplitOptions::SplitMode::SplitByRowCount:
      {
        size_t rowCount = GetRowCount();
        size_t chunkSize = pOptions.SplitCount;
        size_t numChunks = (rowCount + chunkSize - 1) / chunkSize;
        
        for (size_t i = 0; i < numChunks; ++i)
        {
          ExtendedDocument chunk;
          
          // 复制列名
          auto columnNames = GetColumnNames();
          for (size_t col = 0; col < columnNames.size(); ++col)
          {
            chunk.SetColumnName(col, columnNames[col]);
          }
          
          // 复制行数据
          size_t startRow = i * chunkSize;
          size_t endRow = std::min(startRow + chunkSize, rowCount);
          
          for (size_t row = startRow; row < endRow; ++row)
          {
            std::vector<std::string> rowData = GetRow<std::string>(row);
            chunk.InsertRow(chunk.GetRowCount(), rowData);
          }
          
          result.push_back(chunk);
        }
        break;
      }
      
      case SplitOptions::SplitMode::SplitByColumnCount:
      {
        size_t colCount = GetColumnCount();
        size_t chunkSize = pOptions.SplitCount;
        size_t numChunks = (colCount + chunkSize - 1) / chunkSize;
        
        for (size_t i = 0; i < numChunks; ++i)
        {
          ExtendedDocument chunk;
          
          // 复制行名
          auto rowNames = GetRowNames();
          for (size_t row = 0; row < rowNames.size(); ++row)
          {
            chunk.SetRowName(row, rowNames[row]);
          }
          
          // 复制列数据
          size_t startCol = i * chunkSize;
          size_t endCol = std::min(startCol + chunkSize, colCount);
          
          for (size_t col = startCol; col < endCol; ++col)
          {
            std::string colName = GetColumnName(col);
            std::vector<std::string> colData = GetColumn<std::string>(col);
            chunk.InsertColumn(chunk.GetColumnCount(), colData, colName);
          }
          
          result.push_back(chunk);
        }
        break;
      }
      
      case SplitOptions::SplitMode::SplitByFieldValue:
      {
        int fieldIdx = GetColumnIdx(pOptions.FieldName);
        if (fieldIdx < 0)
        {
          throw std::runtime_error("Field name not found: '" + pOptions.FieldName + "'");
        }
        
        // 创建映射，将字段值映射到文档
        std::map<std::string, ExtendedDocument> valueToDoc;
        
        // 初始化每个目标字段值的文档
        for (const auto& value : pOptions.FieldValues)
        {
          valueToDoc[value] = ExtendedDocument();
          
          // 复制列名
          auto columnNames = GetColumnNames();
          for (size_t col = 0; col < columnNames.size(); ++col)
          {
            valueToDoc[value].SetColumnName(col, columnNames[col]);
          }
        }
        
        // 遍历所有行，根据字段值分配到不同文档
        size_t rowCount = GetRowCount();
        for (size_t row = 0; row < rowCount; ++row)
        {
          std::string fieldValue = GetCell<std::string>(fieldIdx, row);
          
          // 检查字段值是否在目标列表中
          auto it = valueToDoc.find(fieldValue);
          if (it != valueToDoc.end())
          {
            std::vector<std::string> rowData = GetRow<std::string>(row);
            it->second.InsertRow(it->second.GetRowCount(), rowData);
          }
        }
        
        // 将映射转换为结果向量
        for (const auto& pair : valueToDoc)
        {
          result.push_back(pair.second);
        }
        break;
      }
    }
    
    return result;
  }

  void ExtendedDocument::SplitToFiles(const SplitOptions& pOptions, const std::string& pOutputPathPattern) const
  {
    auto chunks = Split(pOptions);
    
    for (size_t i = 0; i < chunks.size(); ++i)
    {
      // 替换模式中的占位符为块索引
      std::string outputPath = pOutputPathPattern;
      size_t pos = outputPath.find("{i}");
      if (pos != std::string::npos)
      {
        outputPath.replace(pos, 3, std::to_string(i));
      }
      
      chunks[i].Save(outputPath);
    }
  }

  // 实现数据转换与清洗功能
  void ExtendedDocument::ApplyTransform(const std::string& pColumnName, TransformFunc pTransform)
  {
    int columnIdx = GetColumnIdx(pColumnName);
    if (columnIdx < 0)
    {
      throw std::runtime_error("Column not found: '" + pColumnName + "'");
    }
    
    ApplyTransform(static_cast<size_t>(columnIdx), pTransform);
  }

  void ExtendedDocument::ApplyTransform(size_t pColumnIdx, TransformFunc pTransform)
  {
    size_t rowCount = GetRowCount();
    
    for (size_t row = 0; row < rowCount; ++row)
    {
      std::string cellValue = GetCell<std::string>(pColumnIdx, row);
      std::string transformedValue = pTransform(cellValue);
      SetCell(pColumnIdx, row, transformedValue);
    }
  }

  void ExtendedDocument::ApplyTransformToAll(TransformFunc pTransform)
  {
    size_t rowCount = GetRowCount();
    size_t colCount = GetColumnCount();
    
    for (size_t row = 0; row < rowCount; ++row)
    {
      for (size_t col = 0; col < colCount; ++col)
      {
        std::string cellValue = GetCell<std::string>(col, row);
        std::string transformedValue = pTransform(cellValue);
        SetCell(col, row, transformedValue);
      }
    }
  }

  // 预定义的转换函数
  std::string ExtendedDocument::Trim(const std::string& pStr)
  {
    auto start = std::find_if_not(pStr.begin(), pStr.end(), [](unsigned char ch) { return std::isspace(ch); });
    auto end = std::find_if_not(pStr.rbegin(), pStr.rend(), [](unsigned char ch) { return std::isspace(ch); }).base();
    return (start < end) ? std::string(start, end) : std::string();
  }

  std::string ExtendedDocument::ToUpper(const std::string& pStr)
  {
    std::string result = pStr;
    std::transform(result.begin(), result.end(), result.begin(), ::toupper);
    return result;
  }

  std::string ExtendedDocument::ToLower(const std::string& pStr)
  {
    std::string result = pStr;
    std::transform(result.begin(), result.end(), result.begin(), ::tolower);
    return result;
  }

  std::string ExtendedDocument::RemoveWhitespace(const std::string& pStr)
  {
    std::string result;
    for (char c : pStr)
    {
      if (!std::isspace(c))
      {
        result += c;
      }
    }
    return result;
  }

  std::string ExtendedDocument::FormatDate(const std::string& pStr, const std::string& pInputFormat, const std::string& pOutputFormat)
  {
    // 这里简化实现，实际应用中应该使用更健壮的日期解析库
    // 例如：Howard Hinnant的date库或Boost.DateTime
    return pStr; // 暂时返回原始字符串
  }

  std::string ExtendedDocument::ConvertUnits(const std::string& pStr, double pConversionFactor)
  {
    try
    {
      double value = std::stod(pStr);
      double converted = value * pConversionFactor;
      return std::to_string(converted);
    }
    catch (const std::exception&)
    {
      return pStr; // 转换失败时返回原始字符串
    }
  }

  // 实现CSV与JSON互转
  #ifdef RAPIDCSV_HAS_NLOHMANN_JSON
  nlohmann::json ExtendedDocument::ToJson() const
  {
    nlohmann::json json;
    auto columnNames = GetColumnNames();
    size_t rowCount = GetRowCount();
    
    for (size_t row = 0; row < rowCount; ++row)
    {
      nlohmann::json rowJson;
      for (size_t col = 0; col < columnNames.size(); ++col)
      {
        rowJson[columnNames[col]] = GetCell<std::string>(col, row);
      }
      json.push_back(rowJson);
    }
    
    return json;
  }

  ExtendedDocument ExtendedDocument::FromJson(const nlohmann::json& pJson, const LabelParams& pLabelParams)
  {
    ExtendedDocument doc("", pLabelParams);
    
    if (pJson.empty())
    {
      return doc;
    }
    
    // 提取列名
    std::vector<std::string> columnNames;
    for (const auto& key : pJson[0].items())
    {
      columnNames.push_back(key.key());
    }
    
    // 设置列名
    for (size_t col = 0; col < columnNames.size(); ++col)
    {
      doc.SetColumnName(col, columnNames[col]);
    }
    
    // 添加数据行
    for (const auto& rowJson : pJson)
    {
      std::vector<std::string> rowData;
      for (const auto& columnName : columnNames)
      {
        if (rowJson.contains(columnName))
        {
          rowData.push_back(rowJson[columnName].get<std::string>());
        }
        else
        {
          rowData.push_back("");
        }
      }
      doc.InsertRow(doc.GetRowCount(), rowData);
    }
    
    return doc;
  }
  #else
  // JSON转换功能不可用的占位符
  void* ExtendedDocument::ToJson() const
  {
    throw std::runtime_error("JSON conversion functionality is not available. Please install nlohmann/json library and define RAPIDCSV_HAS_NLOHMANN_JSON.");
  }

  ExtendedDocument ExtendedDocument::FromJson(const void* pJson, const LabelParams& pLabelParams)
  {
    throw std::runtime_error("JSON conversion functionality is not available. Please install nlohmann/json library and define RAPIDCSV_HAS_NLOHMANN_JSON.");
  }
  #endif

  // 实现CSV与XML互转
  #ifdef RAPIDCSV_HAS_PUGIXML
  pugi::xml_node ExtendedDocument::ToXml(pugi::xml_document& pDoc) const
  {
    pugi::xml_node root = pDoc.append_child("csv");
    
    auto columnNames = GetColumnNames();
    size_t rowCount = GetRowCount();
    
    for (size_t row = 0; row < rowCount; ++row)
    {
      pugi::xml_node rowNode = root.append_child("row");
      
      for (size_t col = 0; col < columnNames.size(); ++col)
      {
        pugi::xml_node cellNode = rowNode.append_child(columnNames[col].c_str());
        std::string cellValue = GetCell<std::string>(col, row);
        cellNode.append_child(pugi::node_pcdata).set_value(cellValue.c_str());
      }
    }
    
    return root;
  }

  ExtendedDocument ExtendedDocument::FromXml(const pugi::xml_node& pNode, const LabelParams& pLabelParams)
  {
    ExtendedDocument doc("", pLabelParams);
    
    if (!pNode)
    {
      return doc;
    }
    
    // 提取列名
    std::vector<std::string> columnNames;
    pugi::xml_node firstRow = pNode.first_child();
    if (firstRow)
    {
      pugi::xml_node firstCell = firstRow.first_child();
      while (firstCell)
      {
        columnNames.push_back(firstCell.name());
        firstCell = firstCell.next_sibling();
      }
    }
    
    // 设置列名
    for (size_t col = 0; col < columnNames.size(); ++col)
    {
      doc.SetColumnName(col, columnNames[col]);
    }
    
    // 添加数据行
    pugi::xml_node rowNode = pNode.first_child();
    while (rowNode)
    {
      std::vector<std::string> rowData;
      pugi::xml_node cellNode = rowNode.first_child();
      
      for (size_t col = 0; col < columnNames.size(); ++col)
      {
        if (cellNode && columnNames[col] == cellNode.name())
        {
          rowData.push_back(cellNode.child_value() ? cellNode.child_value() : "");
          cellNode = cellNode.next_sibling();
        }
        else
        {
          rowData.push_back("");
        }
      }
      
      doc.InsertRow(doc.GetRowCount(), rowData);
      rowNode = rowNode.next_sibling();
    }
    
    return doc;
  }
  #else
  // XML转换功能不可用的占位符
  void* ExtendedDocument::ToXml(void* pDoc) const
  {
    throw std::runtime_error("XML conversion functionality is not available. Please install pugixml library and define RAPIDCSV_HAS_PUGIXML.");
  }

  ExtendedDocument ExtendedDocument::FromXml(const void* pElement, const LabelParams& pLabelParams)
  {
    throw std::runtime_error("XML conversion functionality is not available. Please install pugixml library and define RAPIDCSV_HAS_PUGIXML.");
  }
  #endif

  // 实现大数据量处理优化
  void ExtendedDocument::ReadCsvChunk(std::istream& pStream, size_t pChunkSize, std::vector<std::vector<std::string>>& pData) const
  {
    // 简化实现，实际应该使用更高效的分块读取方式
    // 这里只是示例，真实场景需要处理跨块的行和引号
    std::vector<char> buffer(pChunkSize);
    pStream.read(buffer.data(), pChunkSize);
    std::streamsize bytesRead = pStream.gcount();
    
    if (bytesRead > 0)
    {
      std::string chunk(buffer.data(), bytesRead);
      std::stringstream ss(chunk);
      
      std::vector<std::string> row;
      std::string cell;
      
      while (std::getline(ss, cell, mSeparatorParams.mSeparator))
      {
        // 处理换行符
        size_t pos = cell.find('\n');
        if (pos != std::string::npos)
        {
          row.push_back(cell.substr(0, pos));
          pData.push_back(row);
          row.clear();
          
          if (pos + 1 < cell.size())
          {
            row.push_back(cell.substr(pos + 1));
          }
        }
        else
        {
          row.push_back(cell);
        }
      }
      
      if (!row.empty())
      {
        pData.push_back(row);
      }
    }
  }

  ExtendedDocument ExtendedDocument::LoadLargeFile(const std::string& pPath, 
                                                  const LabelParams& pLabelParams, 
                                                  const SeparatorParams& pSeparatorParams, 
                                                  const ConverterParams& pConverterParams, 
                                                  const LineReaderParams& pLineReaderParams, 
                                                  size_t pChunkSize)
  {
    ExtendedDocument doc("", pLabelParams, pSeparatorParams, pConverterParams, pLineReaderParams);
    
    std::ifstream stream(pPath, std::ios::binary);
    if (!stream.is_open())
    {
      throw std::runtime_error("Could not open file: '" + pPath + "'");
    }
    
    // 获取文件大小
    stream.seekg(0, std::ios::end);
    std::streamsize fileSize = stream.tellg();
    stream.seekg(0, std::ios::beg);
    
    // 分块读取文件
    std::vector<std::vector<std::string>> allData;
    std::streamsize bytesRead = 0;
    
    while (bytesRead < fileSize)
    {
      std::vector<std::vector<std::string>> chunkData;
      doc.ReadCsvChunk(stream, pChunkSize, chunkData);
      
      // 将块数据添加到总数据中
      allData.insert(allData.end(), chunkData.begin(), chunkData.end());
      
      bytesRead += pChunkSize;
    }
    
    // 处理数据
    if (!allData.empty())
    {
      // 设置列名
      if (pLabelParams.mColumnNameIdx >= 0 && pLabelParams.mColumnNameIdx < static_cast<int>(allData.size()))
      {
        const auto& columnNames = allData[pLabelParams.mColumnNameIdx];
        for (size_t col = 0; col < columnNames.size(); ++col)
        {
          doc.SetColumnName(col, columnNames[col]);
        }
      }
      
      // 设置行数据
      for (size_t row = 0; row < allData.size(); ++row)
      {
        if (row != static_cast<size_t>(pLabelParams.mColumnNameIdx)) // 跳过列名行
        {
          doc.InsertRow(doc.GetRowCount(), allData[row]);
        }
      }
    }
    
    return doc;
  }

  void ExtendedDocument::SaveLargeFile(const std::string& pPath, size_t pChunkSize) const
  {
    std::ofstream stream(pPath, std::ios::binary | std::ios::trunc);
    if (!stream.is_open())
    {
      throw std::runtime_error("Could not open file for writing: '" + pPath + "'");
    }
    
    // 写入BOM（如果需要）
    if (mHasUtf8BOM)
    {
      stream.write(s_Utf8BOM.data(), 3);
    }
    
    // 分块写入数据
    size_t rowCount = GetRowCount();
    size_t colCount = GetColumnCount();
    std::stringstream chunkStream;
    
    for (size_t row = 0; row < rowCount; ++row)
    {
      for (size_t col = 0; col < colCount; ++col)
      {
        std::string cellValue = GetCell<std::string>(col, row);
        
        // 处理引号
        if (mSeparatorParams.mAutoQuote &&
            ((cellValue.find(mSeparatorParams.mSeparator) != std::string::npos) ||
             (cellValue.find(' ') != std::string::npos) ||
             (cellValue.find('\n') != std::string::npos)))
        {
          // 转义引号
          std::string quotedValue = cellValue;
          const std::string quoteCharStr(1, mSeparatorParams.mQuoteChar);
          size_t pos = 0;
          while ((pos = quotedValue.find(quoteCharStr, pos)) != std::string::npos)
          {
            quotedValue.replace(pos, 1, quoteCharStr + quoteCharStr);
            pos += 2;
          }
          
          chunkStream << quoteCharStr << quotedValue << quoteCharStr;
        }
        else
        {
          chunkStream << cellValue;
        }
        
        if (col < colCount - 1)
        {
          chunkStream << mSeparatorParams.mSeparator;
        }
      }
      
      chunkStream << (mSeparatorParams.mHasCR ? "\r\n" : "\n");
      
      // 当块大小超过阈值时写入文件
      if (chunkStream.tellp() >= static_cast<std::streamoff>(pChunkSize))
      {
        stream << chunkStream.str();
        chunkStream.str("");
        chunkStream.clear();
      }
    }
    
    // 写入剩余数据
    if (!chunkStream.str().empty())
    {
      stream << chunkStream.str();
    }
  }
}