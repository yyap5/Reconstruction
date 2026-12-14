#include "ChargeID.hxx"
#include <iostream>

Float_t ChargeID::GetChargeID(int mode, Float_t InitialPz, std::vector<three_vector> hits){
  std::vector<Float_t> ChargeScoreV;

  if(hits.size() < 3){return 0;}
  for(size_t i=0; i<(hits.size()-2); i++){
    std::vector<three_vector> three_point;
    for(int k=0; k<3; k++){
      three_point.push_back(hits.at(k));
    }
    if(InitialPz >= 0){
      ChargeScoreV.push_back(p_up_down(three_point));
    }
    else if(InitialPz < 0){
      ChargeScoreV.push_back(-1.*p_up_down(three_point));
    }
    hits.erase(hits.begin());
  }


  if(mode == 1){
    ChargeScoreV = winsorization(ChargeScoreV);
  }
  return vec_mean(ChargeScoreV);

}

/*
Float_t ChargeID::GetDirectionFromVertex(
    const std::vector<three_vector>& ReconTrack,
    const three_vector Vertex){
  three_vector ZmaxPoint = ReconTrack.front();
  three_vector ZminPoint = ReconTrack.front();
  for(const auto& v : ReconTrack){
    if(ZmaxPoint.z < v.z){ZmaxPoint = v;} 
    if(ZminPoint.z > v.z){ZminPoint = v;}
  }
  Float_t MaxLen = std::sqrt((Vertex.z - ZmaxPoint.z)*(Vertex.z - ZmaxPoint.z)
      + (Vertex.y - ZmaxPoint.y)*(Vertex.y - ZmaxPoint.y));
  Float_t MinLen = std::sqrt((Vertex.z - ZminPoint.z)*(Vertex.z - ZminPoint.z)
      + (Vertex.y - ZminPoint.y)*(Vertex.y - ZminPoint.y));

  return MaxLen - MinLen;
}
*/


Float_t ChargeID::p_up_down(std::vector<three_vector> hit){

  Float_t sign;
  if (hit.size() != 3) return 100000.;

  std::sort(hit.begin(), hit.end(),
      [](const three_vector& fi, const three_vector& se) {
      return fi.z < se.z;
      });

  Float_t a = hit.at(2).y - hit.at(0).y;
  Float_t b = hit.at(0).z - hit.at(2).z;
  Float_t c = hit.at(2).z * hit.at(0).y - hit.at(0).z * hit.at(2).y;

  Float_t dis = std::fabs(a*hit.at(1).z + b*hit.at(1).y + c) / std::sqrt(a*a + b*b);

  Float_t nom = -a/b * hit.at(1).z - c/b;
  if (hit.at(1).y - nom > 0) sign = 1.;
  if (hit.at(1).y == nom) sign = 0.;
  if (hit.at(1).y - nom < 0) sign = -1.;
  return sign * dis;
}

std::vector<Float_t> ChargeID::winsorization(std::vector<Float_t> v){
  if(v.size() < 4){return v;}
  const Float_t k = 1.5;
  std::sort(v.begin(), v.end());
  Float_t q1, q3;
  if(v.size()%2 == 0){
    std::vector<Float_t> v_small;
    std::vector<Float_t> v_large;
    for(size_t i=0; i<v.size()/2; i++){
      v_small.push_back(v.at(i));
    }
    for(size_t i=v.size()/2; i<v.size(); i++){
      v_large.push_back(v.at(i));
    }
    q1 = median(v_small);
    q3 = median(v_large);
  }
  if(v.size()%2 == 1){
    std::vector<Float_t> v_small;
    std::vector<Float_t> v_large;
    for(size_t i=0; i<(v.size()-1)/2; i++){
      v_small.push_back(v.at(i));
    }
    for(size_t i=(v.size()+1)/2; i<v.size(); i++){
      v_large.push_back(v.at(i));
    }
    q1 = median(v_small);
    q3 = median(v_large);
  }
  Float_t iqr = q3 - q1;
  Float_t mini = q1 - k*iqr;
  Float_t maxi = q3 + k*iqr;

  for(auto& vv : v){
    if(vv < mini){vv = mini;}
    if(vv > maxi){vv = maxi;}
  }
  return v;
}

std::vector<three_vector> ChargeID::GetLongestTrack(
    const std::vector<std::pair<std::vector<two_vector>, std::vector<two_vector>>>& ReconTrack){

  //cal length of 3Drecon track, and choose the longest one for the lepton track
  Float_t MaxLength = 0;
  int MaxLengthTrackID = -1;
  for(size_t i=0; i<ReconTrack.size(); i++){
    Float_t len = GetLen_3Dtrack(ReconTrack.at(i));
    if(MaxLength < len){
      MaxLength = len;
      MaxLengthTrackID = i;
    }
  }
  if(MaxLengthTrackID == -1){
    std::vector<three_vector> vv; 
    vv.push_back(three_vector{0,0,0}); 
    return vv;
  }
  std::pair<std::vector<two_vector>, std::vector<two_vector>> LongestRecon = ReconTrack.at(MaxLengthTrackID);

  std::vector<three_vector> LongestTrack;
  for(const auto& hit : LongestRecon.first){
    LongestTrack.push_back(three_vector{0, hit.y, hit.x});
  }
  return LongestTrack;
}

Float_t ChargeID::vec_mean(std::vector<Float_t> v){
  Float_t sum = 0.;
  for (const auto& vv : v){
    sum += vv;
  }
  return sum / static_cast<Float_t>(v.size());
}

Float_t ChargeID::median(std::vector<Float_t> v){
  std::sort(v.begin(), v.end());
  if(v.size()%2 == 0){
    Float_t me = (v.at(v.size()/2) + v.at(v.size()/2 - 1)) / 2.;
    return me;
  }
  return v.at(v.size()/2);
}

Float_t ChargeID::GetLen_3Dtrack(
    const std::pair<std::vector<two_vector>, std::vector<two_vector>>& recontrack){

  std::pair<std::vector<two_vector>, std::vector<two_vector>> ReconTrack = recontrack;

  InsertZ(ReconTrack);

  Float_t Length = 0;
  for(size_t i=0; i<(ReconTrack.first.size()-1); i++){
    std::vector<two_vector> first_v;
    first_v.push_back(ReconTrack.first.at(i));
    first_v.push_back(ReconTrack.first.at(i+1));
    std::vector<two_vector> second_v;
    second_v.push_back(ReconTrack.second.at(i));
    second_v.push_back(ReconTrack.second.at(i+1));

    Length += GetLen_3Dtrack_seg(std::make_pair(first_v, second_v));

  }

  return Length;
}

Float_t ChargeID::GetLen_3Dtrack_seg(
    const std::pair<std::vector<two_vector>, std::vector<two_vector>>& seg_track){
  Float_t z = std::fabs(seg_track.first.at(0).x - seg_track.first.at(1).x);
  Float_t x = std::fabs(seg_track.first.at(0).y - seg_track.first.at(1).y);
  Float_t y = std::fabs(seg_track.second.at(0).y - seg_track.second.at(1).y);
  return std::sqrt(x*x + y*y + z*z);
}

void ChargeID::InsertZ(std::pair<std::vector<two_vector>, std::vector<two_vector>>& Track){

  for(const auto& first_track : Track.first){
    bool exist_sign = false;
    two_vector less_hit = two_vector{-10000000, 0};
    two_vector more_hit = two_vector{10000000, 0};
    for(const auto& second_track : Track.second){
      if(first_track.x == second_track.x){exist_sign=true;break;}
      if(less_hit.x < second_track.x and second_track.x < first_track.x){less_hit = second_track;}
      if(second_track.x < more_hit.x and first_track.x < second_track.x){more_hit = second_track;}
    }
    if(exist_sign==false){
      Track.second.push_back(two_vector{first_track.x, (less_hit.y+more_hit.y)/2.f});
    }
  }

  for(const auto& first_track : Track.second){
    bool exist_sign = false;
    two_vector less_hit = two_vector{-10000000, 0};
    two_vector more_hit = two_vector{10000000, 0};
    for(const auto& second_track : Track.first){
      if(first_track.x == second_track.x){exist_sign=true;break;}
      if(less_hit.x < second_track.x and second_track.x < first_track.x){less_hit = second_track;}
      if(second_track.x < more_hit.x and first_track.x < second_track.x){more_hit = second_track;}
    }
    if(exist_sign==false){
      Track.first.push_back(two_vector{first_track.x, (less_hit.y+more_hit.y)/2.f});
    }
  }

  //srot
  std::sort(Track.first.begin(), Track.first.end(),
      [](const two_vector& a, const two_vector& b){
      return a.x < b.x;
      });
  std::sort(Track.second.begin(), Track.second.end(),
      [](const two_vector& a, const two_vector& b){
      return a.x < b.x;
      });

}
