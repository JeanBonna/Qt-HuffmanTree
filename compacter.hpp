/**
    @authors: Jean Bonadeo Dal Santo, Felipe M. Fagundes (original ED2/POO version)
          Qt adaptation: Jean Bonadeo Dal Santo
*/
#pragma once
#include <fstream>
#include <cwchar>
#include <iostream>
#include <cstdlib>
#include <bitset>
#include "huffman.hpp"



namespace HT{

class compacter{
    
public:
    compacter(const std::wstring &_encoded, const HT::huffman &_huffman) : encoded(_encoded), huffman(_huffman){}

    /// Função para converter a wstring encoded gerada pela huffman em bytes, além de salvar o arquivo compactado.
    int compactador(const std::string &tarPath);

private:
    std::wstring encoded;
    const HT::huffman &huffman;

    ///Função usada dentro do compacter para obter os meta dados da árvore.
    bool codificator();

};

}