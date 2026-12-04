# A157791 — dominância, certificados e cotas superiores

**a(n) = 7 para 221 ≤ n ≤ 231.** Os sete observadores de `../term220/witness.json` cobrem o quadrado de lado 231 e já pertencem ao de lado 221. Para a cota inferior, 1.188 pontos do quadrado de lado 221 impedem toda cobertura de seis observadores, mesmo permitindo os 461 candidatos até 231. Este argumento aplica as duas inclusões de quadrados sem pressupor monotonicidade de a(n). Em 232, (232,205) está oculto para essa testemunha de sete. O valor ótimo em 232 fica em aberto neste experimento.

## Quantos pontos a dominância remove?

Se V(p) é o conjunto de observadores que veem p, a condição de cobrir q é redundante sempre que V(p) ⊆ V(q). Primeiro unimos máscaras iguais, depois retemos exatamente as máscaras mínimas por inclusão. Ordenar pelo número de bits garante que todo subconjunto próprio apareça antes do seu superconjunto. Um índice invertido permite eliminar rapidamente os subconjuntos candidatos que contêm um observador fora da máscara consultada.

| Lado dos pontos | Lado máximo dos observadores | Pontos | Máscaras distintas | Mínimas | Pontos eliminados |
|---:|---:|---:|---:|---:|---:|
| 201 | 202 | 40.401 | 35.123 | 20.137 | 50,16% |
| 203 | 203 | 41.209 | 35.895 | 20.459 | 50,35% |
| 203 | 219 | 41.209 | 36.111 | 21.255 | 48,42% |

As estimativas por φ descrevem a densidade sobre períodos completos para deslocamento positivo. Na própria borda o deslocamento pode ser zero. No canto existem somente três observadores admissíveis que o veem. A comparação de dominância usa as máscaras exatas no intervalo finito, incluindo o próprio observador.

## Um subconjunto testemunha para cada exclusão

| Pontos até | Observadores até | Orçamento | Pontos no arquivo | Arquivo |
|---:|---:|---:|---:|---|
| 26 | 26 | 4 | 69 | core-26.txt |
| 201 | 202 | 5 | 527 | core-five.txt |
| 203 | 219 | 6 | 1.124 | core-six.txt |
| 221 | 231 | 6 | 1.188 | core-231.txt |

O modo `learn` inicia com zero pontos. Quando os observadores escolhidos cobrem os pontos aprendidos, procura no quadrado um ponto ainda oculto e o acrescenta. O modo `fixed` lê somente os pontos do arquivo e recalcula a visibilidade por MDC. Nenhum dos dois modos exige a minimalidade do subconjunto. A dominância e o aprendizado são experimentos separados.

Para a busca exata, escolhemos o ponto descoberto que tem menos observadores ainda disponíveis. Todo completamento precisa conter pelo menos um deles. Em ordem de índice, cada ramo escolhe esse observador e exclui os irmãos anteriores, particionando os completamentos pelo primeiro observador escolhido que enxerga o ponto. Com uma vaga restante, o programa intersecta as máscaras de todos os pontos ainda descobertos. Uma interseção vazia encerra o ramo. As máscaras têm 512 bits; compilação nativa permite vetorização e contagem de bits pelo compilador. Esta implementação inclui as duas orientações sem precisar de reflexão.

Em 201/202, a busca fixa visitou 748.446 nós e levou cerca de 0,2–0,3 s em uma thread para excluir cinco. Em 203/219, foram 66.678.320 nós para excluir seis; em 221/231, 76.823.133 nós. Nessas duas últimas buscas fixas observamos cerca de 35 s e 41 s respectivamente. Os tempos são da fase de busca, variam com máquina, compilação e carga. A enumeração de sextuplas em `../extension201-219/range.cpp` fornece uma segunda rota para as duas exclusões de seis.

## Relaxação contínua e CDCL

No tabuleiro de lado 203 com candidatos até 203, minimizamos a soma dos pesos, com pesos entre 0 e 1 e cobertura de cada ponto pelo menos 1. HiGHS resolveu a relaxação por adição de restrições violadas. O valor numérico foi **3,292676972384**, com cobertura mínima 0,999999999999995 na avaliação das 41.209 desigualdades. O ótimo inteiro é 7; a razão inteiro/fracionário é aproximadamente **2,13**. Esse único tamanho mede a distância local da relaxação, sem estabelecer sua ordem assintótica.

Para CDCL, a CNF tem uma variável por observador, uma cláusula de cobertura por ponto testemunha e um contador sequencial para o limite de cardinalidade. No núcleo de 26, CaDiCaL 1.9.5 via python-sat 1.9.dev25 retornou UNSAT em cerca de 0,06 s e a prova DRAT passou pelo drat-trim. Sobre os mesmos 527 pontos de 201/202, CaDiCaL com registro de prova excedeu o limite de 120 s. Esse ensaio compara uma codificação e um solver com a ramificação especializada. A prova DRAT arquivada cobre o caso de 26; as exclusões maiores são reproduzíveis pelos respectivos subconjuntos testemunha.

## Tabuleiros maiores

| n | Observadores na testemunha | Método usado |
|---:|---:|---|
| 500 | 8 | Trocas de um observador em configuração de tamanho fixo |
| 2.000 | 10 | Adições gulosas em amostras de pontos ocultos e remoção de redundâncias |
| 10.000 | 12 | Mesmo método |

Cada linha é uma cota superior construtiva. `results.json` contém as coordenadas e sementes. O crivo pré-calcula máscaras de deslocamentos não coprimos; translações e interseções das máscaras dão os pontos ocultos por linha. A construção amostra até 128 desses pontos para escolher a próxima adição. Testamos oito sementes da estratégia gulosa e uma vizinhança de trocas no caso 500. Uma passagem independente usando MDC conferiu integralmente cada testemunha. A curva (π²/6) log(n)/log(log(n)) estima uma escala de comparação; cotas superiores em três tamanhos não determinam a razão assintótica dos ótimos.

## Reprodução

A partir deste diretório, use g++ com C++17 e Python 3. NumPy e SciPy são usados nos experimentos numéricos. python-sat e drat-trim são necessários apenas para a rota SAT. A busca combinatória usa códigos de saída 10 (SAT) e 20 (UNSAT).

```sh
g++ -O3 -march=native -std=c++17 hitting.cpp -o /tmp/a157791-hit
/tmp/a157791-hit 201 202 5 fixed <core-five.txt
/tmp/a157791-hit 203 219 6 fixed <core-six.txt
/tmp/a157791-hit 221 231 6 fixed <core-231.txt
/tmp/a157791-hit 221 231 6 learn >/tmp/core-231.txt
cmp /tmp/core-231.txt core-231.txt

g++ -O3 -march=native -std=c++17 -fopenmp ../extension201-219/range.cpp -o /tmp/a157791-range
OMP_NUM_THREADS=3 /tmp/a157791-range 221 231 >/tmp/range-231.txt
python3 validate.py /tmp/range-231.txt

python3 dominance.py 203 203 /tmp/dominance.json
OPENBLAS_NUM_THREADS=1 python3 relaxation.py 203 203
python3 sat.py core-26.txt 26 4 /tmp/26.cnf --cnf-only
gzip -dc proof-26.drat.gz >/tmp/26.drat
drat-trim /tmp/26.cnf /tmp/26.drat
timeout 120 python3 sat.py core-five.txt 202 5 /tmp/five.cnf --proof /tmp/five.drat

python3 exchange.py
python3 upper.py 2000 --seed 4
python3 upper.py 10000 --seed 6
```

A revisão de drat-trim usada foi `2e3b2dc0ecf938addbd779d42877b6ed69d9a985`. O arquivo de enumeração pode mudar de ordem entre execuções paralelas. O verificador confere todos os lotes pelas contagens binomiais, a ausência de sobreviventes e as testemunhas positivas por MDC.
