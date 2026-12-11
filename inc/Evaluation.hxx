#ifndef EVALUATION_HXX
#define EVALUATION_HXX

#include <TTree.h>
#include <utility>
#include <vector>
#include <unordered_map>
#include <iostream>
#include <set>
#include <cmath>

#include "DataTypes.hxx"

class Evaluation{

  public:

    Evaluation(){
      fReconThresholdRatio = 0.8;
      fThresholdHitNum = 4;
    }

    void SetReconThresholdRatio(Float_t value);
    void SetThresholdHitNum(Float_t value);

    Float_t CalEff( //<efficiency, purity>
        const int& target_event, 
        TTree* G4Track, const std::vector<std::pair<std::vector<two_vector>, std::vector<two_vector>>>& ReconTrack);

    std::pair<Float_t, Float_t> GetPrimaryEff_longest(
        const std::vector<std::pair<std::vector<two_vector>, std::vector<two_vector>>>& ReconTrack,
        const std::vector<two_vector>& PrimaryZY, const std::vector<two_vector>& PrimaryZX
        );

    std::pair<Float_t, Float_t> CalPrimaryEff( //<efficiency, purity>
        const int& target_event, 
        TTree* G4Track, const std::vector<std::pair<std::vector<two_vector>, std::vector<two_vector>>>& ReconTrack);

    //evaluation for kalmanfilter
    // have to shift true G4pos because kalmanfilter shift position
    Float_t CalEff( //<efficiency, purity>
        const int& target_event, 
        TTree* G4Track, const std::unordered_map<int, std::vector<three_vector>>& ReconTrack,
        Float_t ShiftX, Float_t ShiftY, Float_t ShiftZ);

    //Get Geant4 true track
    std::vector<two_vector> GetG4ZY(const int& target_event, TTree* G4Track, 
        Float_t shift_x, Float_t shift_y, Float_t shift_z);
    std::vector<two_vector> GetG4ZX(const int& target_event, TTree* G4Track,
        Float_t shift_x, Float_t shift_y, Float_t shift_z);

    std::unordered_map<int, std::vector<three_vector>> GetG4(const int& target_event, 
        TTree* G4Track, Float_t shift_x, Float_t shift_y, Float_t shift_z);


  private:

    //if true track is reconstructed over this value, 
    //the true track is regarded as reconstructed
    Float_t fReconThresholdRatio;

    //when the true hit is more than this number, 
    //it is regarded as a track.
    //In other words, the track whose track is less than this value is not considerd.
    Int_t fThresholdHitNum; //<= #hits ----> regarded as track


    void ReadG4Track( //Read True G4 Track
        TTree* G4Track, 
        const Int_t& target_event,
        std::unordered_map<int, std::vector<three_vector>>& TrueTrack //<trackID, track points vector>
        );

    std::unordered_set<Float_t> GetFiberPosZ(
        const std::vector<std::pair<std::vector<two_vector>, std::vector<two_vector>>>& ReconTrack);

    //for normal coordinate
    std::unordered_set<Float_t> GetFiberPosZ();

    //for kalman coordinate
    std::unordered_set<Float_t> GetFiberPosZ_kalman(Float_t shift_z);


    //True Track --> True Fiber Hits
    std::unordered_map<int, std::vector<three_vector>> GetTrueFiberHits(
        std::unordered_map<int, std::vector<three_vector>>& TrueTrack, std::unordered_set<Float_t>& FiberPosZ);

    //True Track --> True Primary Hits
    std::unordered_map<int, std::vector<three_vector>> GetTruePrimaryFiberHits(
        std::unordered_map<int, std::vector<three_vector>>& TrueTrack, std::unordered_set<Float_t>& FiberPosZ);

    //get both side of near hit from fiber hit
    three_vector ConvertToFiberHit(
        const Float_t& fiberhit, const std::vector<three_vector>& truetrack);

    //cal tracking efficiency. = 
    //#correctly reconstructed track / #all true track
    //from TrueFiberHits and matched recon tracks
    Float_t GetEfficiency(
        const std::unordered_map<int, std::vector<three_vector>>& TrueFiberHits,
        const std::vector<std::pair<std::vector<two_vector>, std::vector<two_vector>>>& ReconTrack);

    Float_t GetEfficiency_3D(
        const std::unordered_map<int, std::vector<three_vector>>& TrueFiberHits,
        const std::unordered_map<int, std::vector<three_vector>>& ReconTrack);

    std::pair<Float_t, Float_t> GetPrimaryTrackEfficiency(
        //<efficiency, purity>
        //efficiency = correctely selected / true primary
        //purity = correctely selected / whole selected
        const std::unordered_map<int, std::vector<three_vector>>& TrueFiberHits,
        const std::vector<std::pair<std::vector<two_vector>, std::vector<two_vector>>>& ReconTrack);

    Float_t GetMin_threevZ(const std::vector<three_vector>& v);
    Float_t GetMax_threevZ(const std::vector<three_vector>& v);

    Float_t GetLen_twov(const two_vector& one, const two_vector& two);

    Float_t GetLen_threev(const three_vector& one, const three_vector& two);

    Float_t GetLen_3Dtrack(const std::pair<std::vector<two_vector>, std::vector<two_vector>>& ReconTrack);

    Float_t GetLen_3Dtrack_seg(const std::pair<std::vector<two_vector>, std::vector<two_vector>>& seg_track);

    void InsertZ(std::pair<std::vector<two_vector>, std::vector<two_vector>>& Track);

    //True track --> shifted true track for kalman filter coordinate
    std::unordered_map<int, std::vector<three_vector>> ShiftTrack(
        const std::unordered_map<int, std::vector<three_vector>>& TrueTrack,
        Float_t shift_x, Float_t shift_y, Float_t shift_z);

    //shift each coordinate
    Float_t ShiftX(Float_t x, Float_t shift);
    Float_t ShiftY(Float_t y, Float_t shift);
    Float_t ShiftZ(Float_t z, Float_t shift);

};

#endif
