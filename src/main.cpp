#include <lexer/Lexer.h>
#include <parser/Parser.h>
#include <semantic/SemanticAnalyzer.h>
#include <codegen/CodeGenerator.h>
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <cstdlib>
#include <cstdio>
#include <unistd.h>

void printUsage(const char* programName)
{
    std::cerr << "Usage: " << programName << " <input-file> [-o <output-file>] [-S] [-c] [-E]\n";
    std::cerr << "Options:\n";
    std::cerr << "  -o <file>    Write output to <file> (default: a.out for binary, out.s for assembly)\n";
    std::cerr << "  -S           Generate assembly only (default: generate executable)\n";
    std::cerr << "  -c           Compile to object file only\n";
    std::cerr << "  -E           Preprocess only (run C preprocessor and output result)\n";
    std::cerr << "  -P           Enable preprocessing with system cpp before compilation\n";
}

std::string readFile(const std::string& filename)
{
    std::ifstream file(filename);
    if (!file)
    {
        std::cerr << "Error: Cannot open file " << filename << "\n";
        return "";
    }
    
    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

bool writeFile(const std::string& filename, const std::string& content)
{
    std::ofstream file(filename);
    if (!file)
    {
        std::cerr << "Error: Cannot write to file " << filename << "\n";
        return false;
    }
    
    file << content;
    return true;
}

bool runCommand(const std::string& command)
{
    const int result = std::system(command.c_str());
    return result == 0;
}

std::string getTempFilename(const std::string& base)
{
    return "/tmp/spectercc_" + base + "_" + std::to_string(getpid());
}

std::string runPreprocessor(const std::string& inputFile, std::string& outError)
{
    const std::string ppFile = getTempFilename("preprocessed") + ".i";
    // Use gcc -E -x c to force treating input as C code, -P removes line markers for cleaner output
    const std::string command = "gcc -E -P -x c " + inputFile + " -o " + ppFile + " 2>&1";
    
    FILE* pipe = popen(command.c_str(), "r");
    if (!pipe)
    {
        outError = "Failed to run preprocessor";
        return "";
    }
    
    char buffer[128];
    std::string errorOutput;
    while (fgets(buffer, sizeof(buffer), pipe) != nullptr)
    {
        errorOutput += buffer;
    }
    
    const int status = pclose(pipe);
    if (status != 0)
    {
        outError = "Preprocessor failed:\n" + errorOutput;
        return "";
    }
    
    std::string preprocessed = readFile(ppFile);
    std::remove(ppFile.c_str());
    
    return preprocessed;
}

int main(int argc, char* argv[])
{
    if (argc < 2)
    {
        printUsage(argv[0]);
        return 1;
    }
    
    std::string inputFile = argv[1];
    std::string outputFile;
    bool assemblyOnly = false;
    bool objectOnly = false;
    bool preprocessOnly = false;
    bool enablePreprocessing = false;
    bool outputSpecified = false;
    
    for (int i = 2; i < argc; ++i)
    {
        std::string arg = argv[i];
        if (arg == "-o" && i + 1 < argc)
        {
            outputFile = argv[i + 1];
            outputSpecified = true;
            ++i;
        }
        else if (arg == "-S")
        {
            assemblyOnly = true;
        }
        else if (arg == "-c")
        {
            objectOnly = true;
        }
        else if (arg == "-E")
        {
            preprocessOnly = true;
            enablePreprocessing = true;
        }
        else if (arg == "-P")
        {
            enablePreprocessing = true;
        }
    }
    
    if (!outputSpecified)
    {
        if (assemblyOnly)
        {
            outputFile = "out.s";
        }
        else if (objectOnly)
        {
            outputFile = "out.o";
        }
        else if (preprocessOnly)
        {
            outputFile = "out.i";
        }
        else
        {
            outputFile = "a.out";
        }
    }
    
    std::string source;
    
    if (enablePreprocessing)
    {
        std::string ppError;
        source = runPreprocessor(inputFile, ppError);
        if (source.empty())
        {
            std::cerr << ppError << "\n";
            return 1;
        }
        
        if (preprocessOnly)
        {
            if (!writeFile(outputFile, source))
            {
                return 1;
            }
            std::cout << "Preprocessing complete. Output written to " << outputFile << "\n";
            return 0;
        }
    }
    else
    {
        source = readFile(inputFile);
        if (source.empty())
        {
            return 1;
        }
    }
    
    specter::Lexer lexer(source, inputFile);
    auto tokens = lexer.tokenize();
    
    if (lexer.hasErrors())
    {
        std::cerr << "Lexical errors:\n";
        for (const auto& error : lexer.getErrors())
        {
            std::cerr << error << "\n";
        }
        return 1;
    }
    
    specter::Parser parser(tokens);
    auto program = parser.parse();
    
    if (parser.hasErrors())
    {
        std::cerr << "Parsing errors:\n";
        for (const auto& error : parser.getErrors())
        {
            std::cerr << error << "\n";
        }
        return 1;
    }
    
    specter::SemanticAnalyzer analyzer;
    if (!analyzer.analyze(program.get()))
    {
        std::cerr << "Semantic errors:\n";
        for (const auto& error : analyzer.getErrors())
        {
            std::cerr << error << "\n";
        }
        return 1;
    }
    
    specter::CodeGenerator codegen;
    std::string assembly = codegen.generate(program.get());
    
    if (assemblyOnly)
    {
        if (!writeFile(outputFile, assembly))
        {
            return 1;
        }
        std::cout << "Compilation successful. Assembly written to " << outputFile << "\n";
        return 0;
    }
    
    std::string asmFile = getTempFilename("asm") + ".s";
    if (!writeFile(asmFile, assembly))
    {
        return 1;
    }
    
    std::string objFile;
    if (objectOnly)
    {
        objFile = outputFile;
    }
    else
    {
        objFile = getTempFilename("obj") + ".o";
    }
    
    std::string assembleCmd = "as " + asmFile + " -o " + objFile + " 2>&1";
    if (!runCommand(assembleCmd))
    {
        std::cerr << "Error: Assembly failed\n";
        std::remove(asmFile.c_str());
        return 1;
    }
    
    std::remove(asmFile.c_str());
    
    if (objectOnly)
    {
        std::cout << "Compilation successful. Object file written to " << outputFile << "\n";
        return 0;
    }
    
    std::string linkCmd = "ld " + objFile + " -o " + outputFile + " 2>&1";
    if (!runCommand(linkCmd))
    {
        std::cerr << "Error: Linking failed\n";
        std::remove(objFile.c_str());
        return 1;
    }
    std::remove(objFile.c_str());
    
    std::cout << "Compilation successful. Executable written to " << outputFile << "\n";
    
    return 0;
}
