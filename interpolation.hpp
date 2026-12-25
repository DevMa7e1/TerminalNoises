#include <vector>

// Code adapted from:
// Polynomial Interpolators for
// High-Quality Resampling of
// Oversampled Audio - by Olli Niemitalo

double optimal2xInterpolate(double x, std::vector<double>::iterator current){
    float z = x - 1/2.0;
    float even1 = *(current+1) + *current, odd1 = *(current+1) - *current;
    float even2 = *(current+2) + *(current-1), odd2 = *(current+2) - *(current-1);
    float even3 = *(current+3) + *(current-2), odd3 = *(current+3) - *(current-2);
    float c0 = even1*0.37484203669443822 + even2*0.11970939637439368
    + even3*0.00544862268096358;
    float c1 = odd1*0.19253897284651597 + odd2*0.22555179040018719
    + odd3*0.02621377625620669;
    float c2 = even1*-0.154026006475653071 + even2*0.10546111301131367
    + even3*0.04856757454258609;
    float c3 = odd1*-0.06523685579716083 + odd2*-0.04867197815057284
    + odd3*0.04200764942718964;
    float c4 = even1*0.03134095684084392 + even2*-0.04385804833432710
    + even3*0.01249475765486819;
    return (((c4*z+c3)*z+c2)*z+c1)*z+c0;
}

double optimal32xInterpolate(double x, std::vector<double>::iterator current){
    float z = x - 1/2.0;
    float even1 = *(current+1) + *current, odd1 = *(current+1) - *current;
    float even2 = *(current+2) + *(current-1), odd2 = *(current+2) - *(current-1);
    float even3 = *(current+3) + *(current-2), odd3 = *(current+3) - *(current-2);
    float c0 = even1*0.42685983409379380 + even2*0.07238123511170030
    + even3*0.00075893079450573;
    float c1 = odd1*0.35831772348893259 + odd2*0.20451644554758297
    + odd3*0.00562658797241955;
    float c2 = even1*-0.217009177221292431 + even2*0.20051376594086157
    + even3*0.01649541128040211;
    float c3 = odd1*-0.25112715343740988 + odd2*0.04223025992200458
    + odd3*0.02488727472995134;
    float c4 = even1*0.04166946673533273 + even2*-0.06250420114356986
    + even3*0.02083473440841799;
    float c5 = odd1*0.08349799235675044 + odd2*-0.04174912841630993
    + odd3*0.00834987866042734;
    return ((((c5*z+c4)*z+c3)*z+c2)*z+c1)*z+c0;
}