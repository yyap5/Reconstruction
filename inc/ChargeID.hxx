#ifndef CHARGEID_HXX
#define CHARGEID_HXX

#include <vector>
#include <cmath>
#include <algorithm>
#include <functional>

#include "DataTypes.hxx"

class ChargeID{
  public:

    ChargeID() = default;

    std::vector<three_vector> GetLongestTrack(
        const std::vector<std::pair<std::vector<two_vector>, std::vector<two_vector>>>& ReconTrack);
      

    //mode0: mean, mode1 : winsorized mean
    Float_t GetChargeID(int mode, Float_t InitialPz, std::vector<three_vector> hits);


  private:

    Float_t p_up_down(std::vector<three_vector> hit);

    std::vector<Float_t> winsorization(std::vector<Float_t> v);

    Float_t vec_mean(std::vector<Float_t> v);

    Float_t median(std::vector<Float_t> v);

    Float_t GetLen_3Dtrack(
        const std::pair<std::vector<two_vector>, std::vector<two_vector>>& recontrack);

    Float_t GetLen_3Dtrack_seg(
        const std::pair<std::vector<two_vector>, std::vector<two_vector>>& seg_track);

    void InsertZ(std::pair<std::vector<two_vector>, std::vector<two_vector>>& Track);


};
#endif
