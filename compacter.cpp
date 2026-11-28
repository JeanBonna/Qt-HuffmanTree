/**
    @authors: Jean Bonadeo Dal Santo, Felipe M. Fagundes (original ED2/POO version)
          Qt adaptation: Jean Bonadeo Dal Santo
*/
#include "compacter.hpp"


    int HT::compacter::compactador(const std::string &tarPath){
        std::ofstream saida("/tmp/arq_compactado.txt", std::ios::binary);
        if (!saida)
            return 1;

        char byte = 0;
        int rep = 0;
        for (auto c : encoded) {
            if (c == L'1')
                byte |= 1 << (7 - rep);
            if (++rep == 8) {
                saida.put(byte);
                rep = 0;
                byte = 0;
            }
        }
        if (rep > 0)
            saida.put(byte);          // os bits que sobram já estão nas posições altas
        saida.close();
        if (saida.fail())
            return 1;

        if (!codificator())
            return 2;

        // Mesmo formato que o descompacter espera extrair
        const std::string cmd = "tar -cf '" + tarPath + "' -C /tmp codificacao.txt arq_compactado.txt";
        if (system(cmd.c_str()) != 0)
            return 3;

        return 0;
    }

    bool HT::compacter::codificator(){
        std::wofstream saida("/tmp/codificacao.txt");
        if (!saida)
            return false;
        saida << huffman.get_size_tree();
        for (const auto &par : huffman.get_huffman_codes())
            saida << par.first << L' ' << par.second << L'\n';
        saida.close();
        return !saida.fail();
    }
