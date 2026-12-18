// #2
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DIGIT_ROWS 7
#define DIGIT_COLS 5
#define DIGIT_INPUTS (DIGIT_ROWS * DIGIT_COLS)
#define DIGIT_CLASSES 10
#define VARIANTS_PER_DIGIT 40
#define TRAIN_SAMPLES (DIGIT_CLASSES * (VARIANTS_PER_DIGIT + 1))
#define TEST_PER_DIGIT 50
#define LINE_SIZE 128

typedef struct {
    int inputSize;
    int hiddenSize;
    int outputSize;
    double learningRate;
    double *weightsInputHidden;
    double *biasHidden;
    double *weightsHiddenOutput;
    double *biasOutput;
    double *hiddenActivation;
    double *outputActivation;
    unsigned int rngState;
} Network;

typedef struct {
    double *weightsInputHidden;
    double *biasHidden;
    double *weightsHiddenOutput;
    double *biasOutput;
} Gradients;

static const char *digitPatterns[DIGIT_CLASSES][DIGIT_ROWS] = {
    {".###.", "#...#", "#..##", "#.#.#", "##..#", "#...#", ".###."},
    {"..#..", ".##..", "..#..", "..#..", "..#..", "..#..", ".###."},
    {".###.", "#...#", "....#", "...#.", "..#..", ".#...", "#####"},
    {"#####", "...#.", "..#..", "...#.", "....#", "#...#", ".###."},
    {"...#.", "..##.", ".#.#.", "#..#.", "#####", "...#.", "...#."},
    {"#####", "#....", "####.", "....#", "....#", "#...#", ".###."},
    {"..#..", ".#...", "#....", "####.", "#...#", "#...#", ".###."},
    {"#####", "....#", "...#.", "..#..", ".#...", ".#...", ".#..."},
    {".###.", "#...#", "#...#", ".###.", "#...#", "#...#", ".###."},
    {".###.", "#...#", "#...#", ".####", "....#", "...#.", ".#..."}
};

static double *allocateDoubles(int count) {
    double *values = (double *)calloc((size_t)count, sizeof(double));
    if (values == NULL) {
        printf("Out of memory.\n");
        exit(1);
    }
    return values;
}

static unsigned int nextRandom(Network *net) {
    unsigned int x = net->rngState;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    net->rngState = x;
    return x;
}

static double randomUniform(Network *net, double limit) {
    double unit = (double)(nextRandom(net) >> 8) / 16777216.0;
    return (unit * 2.0 - 1.0) * limit;
}

static double sigmoid(double x) {
    if (x < -60.0) {
        return 0.0;
    }
    if (x > 60.0) {
        return 1.0;
    }
    return 1.0 / (1.0 + exp(-x));
}

static Network *createNetwork(int inputSize, int hiddenSize, int outputSize,
                              double learningRate, unsigned int seed) {
    Network *net = (Network *)malloc(sizeof(Network));
    double limitInput;
    double limitHidden;
    int i;
    if (net == NULL) {
        printf("Out of memory.\n");
        exit(1);
    }
    net->inputSize = inputSize;
    net->hiddenSize = hiddenSize;
    net->outputSize = outputSize;
    net->learningRate = learningRate;
    net->rngState = seed == 0 ? 2463534242u : seed;
    net->weightsInputHidden = allocateDoubles(hiddenSize * inputSize);
    net->biasHidden = allocateDoubles(hiddenSize);
    net->weightsHiddenOutput = allocateDoubles(outputSize * hiddenSize);
    net->biasOutput = allocateDoubles(outputSize);
    net->hiddenActivation = allocateDoubles(hiddenSize);
    net->outputActivation = allocateDoubles(outputSize);
    limitInput = sqrt(6.0 / (double)(inputSize + hiddenSize));
    limitHidden = sqrt(6.0 / (double)(hiddenSize + outputSize));
    for (i = 0; i < hiddenSize * inputSize; i++) {
        net->weightsInputHidden[i] = randomUniform(net, limitInput);
    }
    for (i = 0; i < outputSize * hiddenSize; i++) {
        net->weightsHiddenOutput[i] = randomUniform(net, limitHidden);
    }
    return net;
}

static void freeNetwork(Network *net) {
    if (net == NULL) {
        return;
    }
    free(net->weightsInputHidden);
    free(net->biasHidden);
    free(net->weightsHiddenOutput);
    free(net->biasOutput);
    free(net->hiddenActivation);
    free(net->outputActivation);
    free(net);
}

static void forwardPass(Network *net, const double *input) {
    int h;
    int i;
    int o;
    for (h = 0; h < net->hiddenSize; h++) {
        double sum = net->biasHidden[h];
        for (i = 0; i < net->inputSize; i++) {
            sum += net->weightsInputHidden[h * net->inputSize + i] * input[i];
        }
        net->hiddenActivation[h] = sigmoid(sum);
    }
    for (o = 0; o < net->outputSize; o++) {
        double sum = net->biasOutput[o];
        for (h = 0; h < net->hiddenSize; h++) {
            sum += net->weightsHiddenOutput[o * net->hiddenSize + h] *
                   net->hiddenActivation[h];
        }
        net->outputActivation[o] = sigmoid(sum);
    }
}

static double sampleLoss(Network *net, const double *input, const double *target) {
    double total = 0.0;
    int o;
    forwardPass(net, input);
    for (o = 0; o < net->outputSize; o++) {
        double diff = net->outputActivation[o] - target[o];
        total += diff * diff;
    }
    return 0.5 * total / (double)net->outputSize;
}

static Gradients allocateGradients(Network *net) {
    Gradients grads;
    grads.weightsInputHidden = allocateDoubles(net->hiddenSize * net->inputSize);
    grads.biasHidden = allocateDoubles(net->hiddenSize);
    grads.weightsHiddenOutput = allocateDoubles(net->outputSize * net->hiddenSize);
    grads.biasOutput = allocateDoubles(net->outputSize);
    return grads;
}

static void freeGradients(Gradients *grads) {
    free(grads->weightsInputHidden);
    free(grads->biasHidden);
    free(grads->weightsHiddenOutput);
    free(grads->biasOutput);
}

static void computeGradients(Network *net, const double *input,
                             const double *target, Gradients *grads) {
    double *deltaOutput = allocateDoubles(net->outputSize);
    double *deltaHidden = allocateDoubles(net->hiddenSize);
    int h;
    int i;
    int o;
    forwardPass(net, input);
    for (o = 0; o < net->outputSize; o++) {
        double out = net->outputActivation[o];
        deltaOutput[o] = (out - target[o]) / (double)net->outputSize *
                         out * (1.0 - out);
        grads->biasOutput[o] = deltaOutput[o];
        for (h = 0; h < net->hiddenSize; h++) {
            grads->weightsHiddenOutput[o * net->hiddenSize + h] =
                deltaOutput[o] * net->hiddenActivation[h];
        }
    }
    for (h = 0; h < net->hiddenSize; h++) {
        double sum = 0.0;
        double act = net->hiddenActivation[h];
        for (o = 0; o < net->outputSize; o++) {
            sum += deltaOutput[o] * net->weightsHiddenOutput[o * net->hiddenSize + h];
        }
        deltaHidden[h] = sum * act * (1.0 - act);
        grads->biasHidden[h] = deltaHidden[h];
        for (i = 0; i < net->inputSize; i++) {
            grads->weightsInputHidden[h * net->inputSize + i] =
                deltaHidden[h] * input[i];
        }
    }
    free(deltaOutput);
    free(deltaHidden);
}

static double trainSample(Network *net, const double *input, const double *target) {
    Gradients grads = allocateGradients(net);
    double loss = sampleLoss(net, input, target);
    int i;
    computeGradients(net, input, target, &grads);
    for (i = 0; i < net->hiddenSize * net->inputSize; i++) {
        net->weightsInputHidden[i] -= net->learningRate * grads.weightsInputHidden[i];
    }
    for (i = 0; i < net->hiddenSize; i++) {
        net->biasHidden[i] -= net->learningRate * grads.biasHidden[i];
    }
    for (i = 0; i < net->outputSize * net->hiddenSize; i++) {
        net->weightsHiddenOutput[i] -=
            net->learningRate * grads.weightsHiddenOutput[i];
    }
    for (i = 0; i < net->outputSize; i++) {
        net->biasOutput[i] -= net->learningRate * grads.biasOutput[i];
    }
    freeGradients(&grads);
    return loss;
}

static double gradientCheck(void) {
    Network *net = createNetwork(3, 4, 2, 0.5, 12345u);
    double input[3] = {0.2, 0.9, 0.4};
    double target[2] = {1.0, 0.0};
    Gradients grads = allocateGradients(net);
    double maxDifference = 0.0;
    double epsilon = 0.00001;
    double *params[4];
    double *analytic[4];
    int counts[4];
    int group;
    int i;
    computeGradients(net, input, target, &grads);
    params[0] = net->weightsInputHidden;
    params[1] = net->biasHidden;
    params[2] = net->weightsHiddenOutput;
    params[3] = net->biasOutput;
    analytic[0] = grads.weightsInputHidden;
    analytic[1] = grads.biasHidden;
    analytic[2] = grads.weightsHiddenOutput;
    analytic[3] = grads.biasOutput;
    counts[0] = net->hiddenSize * net->inputSize;
    counts[1] = net->hiddenSize;
    counts[2] = net->outputSize * net->hiddenSize;
    counts[3] = net->outputSize;
    for (group = 0; group < 4; group++) {
        for (i = 0; i < counts[group]; i++) {
            double original = params[group][i];
            double lossPlus;
            double lossMinus;
            double numeric;
            double difference;
            params[group][i] = original + epsilon;
            lossPlus = sampleLoss(net, input, target);
            params[group][i] = original - epsilon;
            lossMinus = sampleLoss(net, input, target);
            params[group][i] = original;
            numeric = (lossPlus - lossMinus) / (2.0 * epsilon);
            difference = fabs(numeric - analytic[group][i]);
            if (difference > maxDifference) {
                maxDifference = difference;
            }
        }
    }
    freeGradients(&grads);
    freeNetwork(net);
    return maxDifference;
}

static void digitInput(int digit, double *input) {
    int row;
    int col;
    for (row = 0; row < DIGIT_ROWS; row++) {
        for (col = 0; col < DIGIT_COLS; col++) {
            input[row * DIGIT_COLS + col] =
                digitPatterns[digit][row][col] == '#' ? 1.0 : 0.0;
        }
    }
}

static void noisyDigitInput(Network *noiseSource, int digit, int flips,
                            double *input) {
    int f;
    digitInput(digit, input);
    for (f = 0; f < flips; f++) {
        int index = (int)(nextRandom(noiseSource) % (unsigned int)DIGIT_INPUTS);
        input[index] = input[index] > 0.5 ? 0.0 : 1.0;
    }
}

static int predictedDigit(Network *net, const double *input) {
    int best = 0;
    int o;
    forwardPass(net, input);
    for (o = 1; o < net->outputSize; o++) {
        if (net->outputActivation[o] > net->outputActivation[best]) {
            best = o;
        }
    }
    return best;
}

static int readLine(char *buffer, int size) {
    size_t length;
    if (fgets(buffer, size, stdin) == NULL) {
        return 0;
    }
    length = strlen(buffer);
    while (length > 0 && (buffer[length - 1] == '\n' || buffer[length - 1] == '\r')) {
        buffer[--length] = '\0';
    }
    return 1;
}

static int readInteger(const char *prompt, int *value) {
    char line[LINE_SIZE];
    char *end;
    long parsed;
    printf("%s", prompt);
    fflush(stdout);
    if (!readLine(line, LINE_SIZE)) {
        return 0;
    }
    parsed = strtol(line, &end, 10);
    while (*end == ' ' || *end == '\t') {
        end++;
    }
    if (end == line || *end != '\0') {
        return -1;
    }
    *value = (int)parsed;
    return 1;
}

static Network *xorNetwork = NULL;
static Network *digitNetwork = NULL;
static int hiddenSetting = 32;
static double learningRateSetting = 0.5;

static int runXor(int verbose) {
    double inputs[4][2] = {{0.0, 0.0}, {0.0, 1.0}, {1.0, 0.0}, {1.0, 1.0}};
    double targets[4][1] = {{0.0}, {1.0}, {1.0}, {0.0}};
    int epochs = 5000;
    int epoch;
    int sample;
    int correct = 0;
    double firstLoss = 0.0;
    double lastLoss = 0.0;
    freeNetwork(xorNetwork);
    xorNetwork = createNetwork(2, 8, 1, 1.0, 42u);
    for (epoch = 0; epoch <= epochs; epoch++) {
        double total = 0.0;
        for (sample = 0; sample < 4; sample++) {
            total += sampleLoss(xorNetwork, inputs[sample], targets[sample]);
        }
        lastLoss = total / 4.0;
        if (epoch == 0) {
            firstLoss = lastLoss;
        }
        if (verbose && (epoch == 0 || epoch % 1000 == 0 || epoch == epochs)) {
            printf("Epoch %5d   loss %.6f\n", epoch, lastLoss);
        }
        if (epoch == epochs) {
            break;
        }
        for (sample = 0; sample < 4; sample++) {
            trainSample(xorNetwork, inputs[sample], targets[sample]);
        }
    }
    printf("XOR network: 2 inputs, 8 hidden neurons, 1 output, sigmoid, "
           "learning rate 1.0, seed 42.\n");
    printf("Loss fell from %.6f to %.6f over %d epochs.\n",
           firstLoss, lastLoss, epochs);
    for (sample = 0; sample < 4; sample++) {
        double output;
        int predicted;
        forwardPass(xorNetwork, inputs[sample]);
        output = xorNetwork->outputActivation[0];
        predicted = output >= 0.5 ? 1 : 0;
        if (predicted == (int)targets[sample][0]) {
            correct++;
        }
        printf("Input %.0f %.0f   target %.0f   output %.4f   predicted %d\n",
               inputs[sample][0], inputs[sample][1], targets[sample][0],
               output, predicted);
    }
    printf("XOR result: %d of 4 correct.\n", correct);
    return correct == 4 && lastLoss < 0.01;
}

static double digitAccuracy(Network *net, int noisy, unsigned int seed) {
    Network *noiseSource = createNetwork(1, 1, 1, 0.0, seed);
    double input[DIGIT_INPUTS];
    int correct = 0;
    int total = 0;
    int digit;
    int trial;
    int trials = noisy ? TEST_PER_DIGIT : 1;
    for (digit = 0; digit < DIGIT_CLASSES; digit++) {
        for (trial = 0; trial < trials; trial++) {
            if (noisy) {
                int flips = 1 + (int)(nextRandom(noiseSource) % 3u);
                noisyDigitInput(noiseSource, digit, flips, input);
            } else {
                digitInput(digit, input);
            }
            if (predictedDigit(net, input) == digit) {
                correct++;
            }
            total++;
        }
    }
    freeNetwork(noiseSource);
    return 100.0 * (double)correct / (double)total;
}

static int runDigits(int verbose) {
    static double trainInputs[TRAIN_SAMPLES][DIGIT_INPUTS];
    static double trainTargets[TRAIN_SAMPLES][DIGIT_CLASSES];
    int order[TRAIN_SAMPLES];
    Network *noiseSource = createNetwork(1, 1, 1, 0.0, 777u);
    int epochs = 250;
    int epoch;
    int sample = 0;
    int digit;
    int variant;
    int i;
    double firstLoss = 0.0;
    double lastLoss = 0.0;
    double cleanAccuracy;
    double noisyAccuracy;
    for (digit = 0; digit < DIGIT_CLASSES; digit++) {
        for (variant = 0; variant <= VARIANTS_PER_DIGIT; variant++) {
            int flips = variant == 0 ? 0 : 1 + (int)(nextRandom(noiseSource) % 3u);
            noisyDigitInput(noiseSource, digit, flips, trainInputs[sample]);
            for (i = 0; i < DIGIT_CLASSES; i++) {
                trainTargets[sample][i] = i == digit ? 1.0 : 0.0;
            }
            order[sample] = sample;
            sample++;
        }
    }
    freeNetwork(noiseSource);
    freeNetwork(digitNetwork);
    digitNetwork = createNetwork(DIGIT_INPUTS, hiddenSetting, DIGIT_CLASSES,
                                 learningRateSetting, 2026u);
    for (epoch = 0; epoch <= epochs; epoch++) {
        double total = 0.0;
        for (i = 0; i < TRAIN_SAMPLES; i++) {
            total += sampleLoss(digitNetwork, trainInputs[i], trainTargets[i]);
        }
        lastLoss = total / (double)TRAIN_SAMPLES;
        if (epoch == 0) {
            firstLoss = lastLoss;
        }
        if (verbose && (epoch == 0 || epoch % 50 == 0 || epoch == epochs)) {
            printf("Epoch %4d   loss %.6f\n", epoch, lastLoss);
        }
        if (epoch == epochs) {
            break;
        }
        for (i = TRAIN_SAMPLES - 1; i > 0; i--) {
            int j = (int)(nextRandom(digitNetwork) % (unsigned int)(i + 1));
            int temp = order[i];
            order[i] = order[j];
            order[j] = temp;
        }
        for (i = 0; i < TRAIN_SAMPLES; i++) {
            trainSample(digitNetwork, trainInputs[order[i]],
                        trainTargets[order[i]]);
        }
    }
    cleanAccuracy = digitAccuracy(digitNetwork, 0, 1u);
    noisyAccuracy = digitAccuracy(digitNetwork, 1, 999331u);
    printf("Digit network: %d inputs (5x7 pixels), %d hidden neurons, "
           "%d outputs, learning rate %.2f, seed 2026.\n",
           DIGIT_INPUTS, hiddenSetting, DIGIT_CLASSES, learningRateSetting);
    printf("Trained on %d samples (each digit plus %d noisy variants) "
           "for %d epochs.\n", TRAIN_SAMPLES, VARIANTS_PER_DIGIT, epochs);
    printf("Loss fell from %.6f to %.6f.\n", firstLoss, lastLoss);
    printf("Clean digit accuracy: %.1f%% (10 of 10 expected).\n", cleanAccuracy);
    printf("Held-out noisy accuracy: %.1f%% (%d unseen variants, "
           "1 to 3 flipped pixels each).\n",
           noisyAccuracy, DIGIT_CLASSES * TEST_PER_DIGIT);
    return cleanAccuracy == 100.0 && noisyAccuracy >= 90.0;
}

static void printPattern(const double *input) {
    int row;
    int col;
    for (row = 0; row < DIGIT_ROWS; row++) {
        for (col = 0; col < DIGIT_COLS; col++) {
            putchar(input[row * DIGIT_COLS + col] > 0.5 ? '#' : '.');
        }
        putchar('\n');
    }
}

static void classifyPattern(const double *input) {
    double total = 0.0;
    int best;
    int o;
    if (digitNetwork == NULL) {
        printf("Training the digit recognizer first.\n");
        runDigits(0);
    }
    printPattern(input);
    best = predictedDigit(digitNetwork, input);
    for (o = 0; o < DIGIT_CLASSES; o++) {
        total += digitNetwork->outputActivation[o];
    }
    printf("Prediction: %d\n", best);
    printf("Confidence per digit:\n");
    for (o = 0; o < DIGIT_CLASSES; o++) {
        double confidence = total > 0.0
                                ? 100.0 * digitNetwork->outputActivation[o] / total
                                : 0.0;
        int bars = (int)(confidence / 2.0 + 0.5);
        int b;
        printf("  %d  %5.1f%%  ", o, confidence);
        for (b = 0; b < bars; b++) {
            putchar('#');
        }
        putchar('\n');
    }
}

static int classifyMenu(void) {
    int choice;
    int status = readInteger(
        "1. Sample digit   2. Noisy sample digit   3. Type your own pattern\n"
        "Choose: ", &choice);
    double input[DIGIT_INPUTS];
    if (status == 0) {
        return 0;
    }
    if (status < 0 || choice < 1 || choice > 3) {
        printf("Invalid choice.\n");
        return 1;
    }
    if (choice == 1 || choice == 2) {
        int digit;
        status = readInteger("Digit (0-9): ", &digit);
        if (status == 0) {
            return 0;
        }
        if (status < 0 || digit < 0 || digit > 9) {
            printf("Invalid digit.\n");
            return 1;
        }
        if (choice == 1) {
            digitInput(digit, input);
        } else {
            Network *noiseSource = createNetwork(1, 1, 1, 0.0, 4242u);
            noisyDigitInput(noiseSource, digit, 3, input);
            freeNetwork(noiseSource);
            printf("Sample digit %d with 3 flipped pixels:\n", digit);
        }
        classifyPattern(input);
        return 1;
    }
    printf("Type %d lines of %d characters. Use # for a filled pixel "
           "and . for empty.\n", DIGIT_ROWS, DIGIT_COLS);
    {
        int row;
        int col;
        char line[LINE_SIZE];
        for (row = 0; row < DIGIT_ROWS; row++) {
            printf("Row %d: ", row + 1);
            fflush(stdout);
            if (!readLine(line, LINE_SIZE)) {
                return 0;
            }
            if ((int)strlen(line) != DIGIT_COLS) {
                printf("Each row needs exactly %d characters.\n", DIGIT_COLS);
                return 1;
            }
            for (col = 0; col < DIGIT_COLS; col++) {
                if (line[col] == '#' || line[col] == '1') {
                    input[row * DIGIT_COLS + col] = 1.0;
                } else if (line[col] == '.' || line[col] == '0' || line[col] == ' ') {
                    input[row * DIGIT_COLS + col] = 0.0;
                } else {
                    printf("Use # or . only.\n");
                    return 1;
                }
            }
        }
    }
    classifyPattern(input);
    return 1;
}

static void networkStatistics(const char *label, Network *net) {
    int counts[4];
    double *groups[4];
    int totalParams = 0;
    double sumAbs = 0.0;
    double minValue = 0.0;
    double maxValue = 0.0;
    int group;
    int i;
    if (net == NULL) {
        printf("%s network: not trained yet.\n", label);
        return;
    }
    groups[0] = net->weightsInputHidden;
    groups[1] = net->biasHidden;
    groups[2] = net->weightsHiddenOutput;
    groups[3] = net->biasOutput;
    counts[0] = net->hiddenSize * net->inputSize;
    counts[1] = net->hiddenSize;
    counts[2] = net->outputSize * net->hiddenSize;
    counts[3] = net->outputSize;
    for (group = 0; group < 4; group++) {
        for (i = 0; i < counts[group]; i++) {
            double value = groups[group][i];
            sumAbs += fabs(value);
            if (totalParams == 0 || value < minValue) {
                minValue = value;
            }
            if (totalParams == 0 || value > maxValue) {
                maxValue = value;
            }
            totalParams++;
        }
    }
    printf("%s network: %d inputs, %d hidden, %d outputs, "
           "learning rate %.2f.\n",
           label, net->inputSize, net->hiddenSize, net->outputSize,
           net->learningRate);
    printf("  Parameters: %d   mean |weight| %.4f   range [%.4f, %.4f]\n",
           totalParams, sumAbs / (double)totalParams, minValue, maxValue);
}

static int settingsMenu(void) {
    int hidden;
    int rateChoice;
    int status = readInteger("Hidden neurons for the digit network (4-128): ",
                             &hidden);
    if (status == 0) {
        return 0;
    }
    if (status < 0 || hidden < 4 || hidden > 128) {
        printf("Invalid hidden size. Keeping %d.\n", hiddenSetting);
        return 1;
    }
    status = readInteger(
        "Learning rate: 1. 0.10   2. 0.30   3. 0.50   4. 1.00\nChoose: ",
        &rateChoice);
    if (status == 0) {
        return 0;
    }
    if (status < 0 || rateChoice < 1 || rateChoice > 4) {
        printf("Invalid choice. Settings unchanged.\n");
        return 1;
    }
    hiddenSetting = hidden;
    learningRateSetting = rateChoice == 1 ? 0.10
                          : rateChoice == 2 ? 0.30
                          : rateChoice == 3 ? 0.50
                                            : 1.00;
    printf("Settings saved: %d hidden neurons, learning rate %.2f. "
           "Train the digit recognizer to apply them.\n",
           hiddenSetting, learningRateSetting);
    return 1;
}

static void howItWorks(void) {
    printf("How it works\n");
    printf("A multilayer perceptron: inputs feed a hidden layer, the hidden\n");
    printf("layer feeds the outputs, and every connection has a weight.\n");
    printf("Each neuron applies the sigmoid function 1 / (1 + e^-x).\n");
    printf("Training compares outputs with targets, measures the loss,\n");
    printf("and backpropagation computes how much each weight contributed\n");
    printf("to the error. Gradient descent then nudges every weight a\n");
    printf("small step downhill. Repeat over many epochs and the loss\n");
    printf("falls: the network has learned.\n");
    printf("XOR is the classic proof that a hidden layer matters: no single\n");
    printf("straight line separates its outputs, but a hidden layer can.\n");
    printf("The digit recognizer reads 5x7 pixel patterns (35 inputs) and\n");
    printf("outputs a score for each digit 0-9. It trains on each clean\n");
    printf("digit plus noisy variants with flipped pixels, so it can read\n");
    printf("imperfect handwriting-style patterns too.\n");
    printf("Weights start from a seeded random generator, so every run\n");
    printf("reproduces the same training exactly.\n");
}

static int runAllTests(void) {
    double maxDifference;
    int xorOk;
    int digitsOk;
    printf("Gradient check (analytic backpropagation vs numerical):\n");
    maxDifference = gradientCheck();
    printf("Maximum gradient difference: %.3e\n", maxDifference);
    printf("\nXOR training:\n");
    xorOk = runXor(1);
    printf("\nDigit recognizer training:\n");
    digitsOk = runDigits(1);
    printf("\nAll tests: gradient %s, XOR %s, digits %s.\n",
           maxDifference < 0.000001 ? "PASS" : "FAIL",
           xorOk ? "PASS" : "FAIL",
           digitsOk ? "PASS" : "FAIL");
    return maxDifference < 0.000001 && xorOk && digitsOk ? 0 : 1;
}

int main(int argc, char **argv) {
    int choice;
    int status;
    if (argc > 1) {
        if (strcmp(argv[1], "xor") == 0) {
            return runXor(1) ? 0 : 1;
        }
        if (strcmp(argv[1], "digits") == 0) {
            return runDigits(1) ? 0 : 1;
        }
        if (strcmp(argv[1], "gradcheck") == 0) {
            double maxDifference = gradientCheck();
            printf("Maximum gradient difference: %.3e\n", maxDifference);
            return maxDifference < 0.000001 ? 0 : 1;
        }
        if (strcmp(argv[1], "test") == 0) {
            return runAllTests();
        }
        printf("Usage: %s [xor | digits | gradcheck | test]\n", argv[0]);
        return 1;
    }
    printf("P10 Neural Network from Scratch\n");
    printf("A multilayer perceptron with backpropagation, written in pure C.\n");
    for (;;) {
        printf("\n1. Train XOR\n");
        printf("2. Train digit recognizer\n");
        printf("3. Classify a digit pattern\n");
        printf("4. Network statistics\n");
        printf("5. Settings (hidden neurons, learning rate)\n");
        printf("6. Gradient check\n");
        printf("7. How it works\n");
        printf("8. Exit\n");
        status = readInteger("Choose: ", &choice);
        if (status == 0) {
            printf("\nInput closed. Goodbye.\n");
            break;
        }
        if (status < 0 || choice < 1 || choice > 8) {
            printf("Invalid choice. Enter a number from 1 to 8.\n");
            continue;
        }
        if (choice == 8) {
            printf("Goodbye.\n");
            break;
        }
        if (choice == 1) {
            runXor(1);
        } else if (choice == 2) {
            runDigits(1);
        } else if (choice == 3) {
            if (!classifyMenu()) {
                printf("\nInput closed. Goodbye.\n");
                break;
            }
        } else if (choice == 4) {
            networkStatistics("XOR", xorNetwork);
            networkStatistics("Digit", digitNetwork);
        } else if (choice == 5) {
            if (!settingsMenu()) {
                printf("\nInput closed. Goodbye.\n");
                break;
            }
        } else if (choice == 6) {
            printf("Maximum gradient difference: %.3e\n", gradientCheck());
            printf("Near zero means backpropagation gradients are correct.\n");
        } else if (choice == 7) {
            howItWorks();
        }
    }
    freeNetwork(xorNetwork);
    freeNetwork(digitNetwork);
    return 0;
}
